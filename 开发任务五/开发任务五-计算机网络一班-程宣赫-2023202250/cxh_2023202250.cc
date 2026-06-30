#include <iostream>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include<deque>
#include "controller.hh"
#include "timestamp.hh"

using namespace std;


namespace 
{
  enum class CongestionState {Cubic, Vegas, BBR};
  const char* state_to_string(CongestionState state) 
  {
    switch (state) {
      case CongestionState::Cubic: return "Cubic";
      case CongestionState::Vegas: return "Vegas";
      case CongestionState::BBR:   return "BBR";
      default: return "Unknown";
    }
  }

  CongestionState current_state = CongestionState::Cubic;

  double cwnd = 1.0;
  double est_rtt = 100;
  double last_bandwidth = 0.0;
  double cubic_C = 0.4;
  double K = 0;

  uint64_t max_cwnd = 0;
  uint64_t min_rtt = 1e9;
  //uint64_t last_ack_time = 0;
  uint64_t last_send_time = 0;
  uint64_t start_time = timestamp_ms();
  //uint64_t last_min_rtt_update_time = 0;
  uint64_t vegas_stable_rtt_count = 0;
  uint64_t bbr_rtt_exceed_count = 0;
  //uint64_t acked_since_last_bw_update = 0;
  //uint64_t last_bw_update_time = start_time;
  uint64_t bw_start_time = 0; // 本次聚合起始时间戳
  uint64_t bw_delivered = 0;  // 本次聚合确认的数据包数
  
  std::deque<double> bw_samples;
  const size_t max_bw_samples = 20;

  uint64_t bbr_probe_start_time = 0;

  uint64_t interval = 0;



  std::unordered_map<uint64_t, uint64_t> send_times;
}




/* Default constructor */
Controller::Controller( const bool debug )
  : debug_( debug )
{}

/* Get current window size, in datagrams */
unsigned int Controller::window_size()
{
  unsigned int window = std::max(1U, static_cast<unsigned int>(cwnd));

  if (debug_) 
  {
    cerr << "At time " << timestamp_ms()
         << " current state: ";

    switch (current_state) 
    {
      case CongestionState::Cubic:
        cerr << "Cubic";
        break;
      case CongestionState::Vegas:
        cerr << "Vegas";
        break;
      case CongestionState::BBR:
        cerr << "BBR";
        break;
    }

    cerr << ", window size = " << window << endl;
  }

  return cwnd;
}

/* A datagram was sent */
void Controller::datagram_was_sent( const uint64_t sequence_number,
				    /* of the sent datagram */
				    const uint64_t send_timestamp,
                                    /* in milliseconds */
				    const bool after_timeout
				    /* datagram was sent because of a timeout */ )
{

  // 记录发送时间戳，用于后续ACK计算RTT
  send_times[sequence_number] = send_timestamp;

  // 记录最近一次的发送时间
  last_send_time = send_timestamp;

  if (after_timeout) 
  {
    // 超时 → 认为网络出现严重拥塞，回退窗口
    cwnd = std::max(1.0, cwnd / 2);  // AIMD 式回退

    // 回退到 Cubic 状态重新探测
    current_state = CongestionState::Cubic;

    // 重设 Cubic 探测起点
    start_time = send_timestamp;
    max_cwnd = static_cast<uint64_t>(cwnd);
    K = cbrt(max_cwnd / cubic_C);

    vegas_stable_rtt_count = 0;
    bbr_rtt_exceed_count = 0;


    if (debug_) {
      cerr << "[Timeout detected] Halving cwnd to " << cwnd << ", switching to Cubic" << endl;
    }
  }

  if (debug_) 
  {
    cerr << "Sent datagram " << sequence_number
         << " at time " << send_timestamp
         << (after_timeout ? " [timeout]" : "") << endl;
  }
  
}

/* An ack was received */
void Controller::ack_received( const uint64_t sequence_number_acked,
			       /* what sequence number was acknowledged */
			       const uint64_t send_timestamp_acked,
			       /* when the acknowledged datagram was sent (sender's clock) */
			       const uint64_t recv_timestamp_acked,
			       /* when the acknowledged datagram was received (receiver's clock)*/
			       const uint64_t timestamp_ack_received )
                               /* when the ack was received (by sender) */
{
  (void)recv_timestamp_acked;
  (void)state_to_string;
  // ==== 1. RTT 计算 ====
  uint64_t rtt = timestamp_ack_received - send_timestamp_acked;
  est_rtt = 0.875 * est_rtt + 0.125 * rtt;  // 平滑估计 RTT
  min_rtt = std::min(min_rtt, rtt);


  // ==== 2. 更新带宽估计（多ACK聚合方式） ====
  if (bw_start_time == 0) {
    bw_start_time = timestamp_ack_received;
    bw_delivered = 1;
  } else {
    bw_delivered++;
    interval = timestamp_ack_received - bw_start_time;

    if (interval >= min_rtt) {
      double sample_bw = static_cast<double>(bw_delivered) / interval; // 包/ms

      if (bw_samples.size() >= max_bw_samples) {
        bw_samples.pop_front();
      }
      bw_samples.push_back(sample_bw);
      last_bandwidth = *std::max_element(bw_samples.begin(), bw_samples.end());

      // 重置计数器
      bw_start_time = timestamp_ack_received;
      bw_delivered = 0;
    }
  }
  
  cout << "(cwnd: " << cwnd << " )" 
       << "(state: " << state_to_string(current_state) << " )"
       << "(rtt: " << rtt << " )"
       << "(est_rtt: " << est_rtt << " )"
       << "(min_rtt: " << min_rtt << " )" 
       << "(bandwidth: " << last_bandwidth << " )"
       << "(inteval: " << interval << " )"   
       << "(bw_delivered: " << bw_delivered << " )"
       << endl;

  // ==== 3. 状态逻辑切换 + cwnd 更新 ====
  switch (current_state) 
  {
    case CongestionState::Cubic: 
    {
      if (max_cwnd == 0) 
      {
        max_cwnd = std::max(static_cast<uint64_t>(cwnd * 1.5), 2UL);
        start_time = timestamp_ack_received;
        K = cbrt(max_cwnd / cubic_C);

        if (debug_) 
          cerr << "[Cubic initialized] max_cwnd=" << max_cwnd << " K=" << K << endl;
      }

      double t = (timestamp_ack_received - start_time) / 1000.0; // 秒
      double target = cubic_C * pow(t - K, 3) + max_cwnd;
      cwnd = std::max(cwnd, target);

      if (rtt > 1.5 * min_rtt) 
      {
        current_state = CongestionState::Vegas;

        if (debug_) 
          cerr << "[Switching to Vegas]" << endl;
      }
      break;
    }

    case CongestionState::Vegas: 
    {
      if (rtt > 1.5 * est_rtt) 
        cwnd = std::max(1.0, cwnd * 0.9); // 拥塞感知，慢慢减速
      else 
      {
        cwnd += 1.0 / cwnd;  // 增加得更保守
        if(rtt < 1.2 * est_rtt)
          vegas_stable_rtt_count++;
        else
          vegas_stable_rtt_count = 0;

        if (vegas_stable_rtt_count > 5 && cwnd > 20) 
        {
          current_state = CongestionState::BBR;
          vegas_stable_rtt_count = 0; 
          if (debug_) 
            cerr << "[Switching to BBR]" << endl;
        }

      }
      break;
    }

    case CongestionState::BBR: 
    {
      if(timestamp_ack_received - bbr_probe_start_time > 10)
      {
        bbr_probe_start_time = timestamp_ack_received;
        // 每轮探测性提升窗口一点点
        cwnd += 20.0;
      }

      double target_cwnd = last_bandwidth * min_rtt;
      double delta = target_cwnd - cwnd;
      cwnd += 0.5 * delta; 
      // if (delta > 0)
      //   cwnd += 0.3 * delta;  // 更快增长
      // else
      //   cwnd += 0.1 * delta;  // 缓慢减少


      if(rtt > 1.4 * est_rtt)
        bbr_rtt_exceed_count++;
      else
        bbr_rtt_exceed_count = 0;

      if(bbr_rtt_exceed_count >= 3)
      {
        current_state = CongestionState::Cubic;
        max_cwnd = std::max(max_cwnd, static_cast<uint64_t>(cwnd));
        start_time = timestamp_ack_received;
        K = cbrt(max_cwnd / cubic_C);  // 更新 Cubic 拐点
        bbr_rtt_exceed_count = 0;

        if (debug_) 
          cerr << "[Switching back to Cubic]" << endl;
      }

      break;
    }
  }

  // if (timestamp_ack_received - last_min_rtt_update_time > 20000 /*10s*/) 
  // {
  //   min_rtt = rtt;  // 重置为当前 RTT
  //   last_min_rtt_update_time = timestamp_ack_received;
  // }

  // ==== 4. 清除过期的发送记录 ====
  send_times.erase(sequence_number_acked);

  if (debug_) {
    cerr << "ACK for " << sequence_number_acked
         << ", RTT = " << rtt
         << ", cwnd = " << cwnd
         << ", state = ";
    switch (current_state) {
      case CongestionState::Cubic: cerr << "Cubic"; break;
      case CongestionState::Vegas: cerr << "Vegas"; break;
      case CongestionState::BBR:   cerr << "BBR"; break;
    }
    cerr << endl;
  }
  // cout << "(cwnd: " << cwnd << " )" 
  //      << "(next state: " << state_to_string(current_state) << " )" 
  //      << "(min_rtt: " << min_rtt << " )" 
  //      << "(bandwidth: " << last_bandwidth << " )"
  //      << endl;


}

/* How long to wait (in milliseconds) if there are no acks
   before sending one more datagram */
unsigned int Controller::timeout_ms()
{
  double timeout = 0;

  switch (current_state) 
  {
    case CongestionState::Cubic:
      timeout = 2.1 * est_rtt;
      break;

    case CongestionState::Vegas:
      timeout = 2.0 * est_rtt;
      break;

    case CongestionState::BBR:
      timeout = 1.9 * est_rtt;
      break;
  }

  unsigned int timeout_result = std::min(2000U, std::max(200U, static_cast<unsigned int>(timeout)));

  if (debug_) 
  {
    cerr << "Timeout = " << timeout_result << " ms (est_rtt = " << est_rtt << " ms, state = ";
    switch (current_state) 
    {
      case CongestionState::Cubic: 
      {
        cerr << "Cubic"; 
        break;
      }
      case CongestionState::Vegas: 
      {
        cerr << "Vegas"; 
        break;
      }
      case CongestionState::BBR: 
      {
        cerr << "BBR"; 
        break;
      }
    }
    cerr << ")" << endl;
  }

  return timeout_result;
}
