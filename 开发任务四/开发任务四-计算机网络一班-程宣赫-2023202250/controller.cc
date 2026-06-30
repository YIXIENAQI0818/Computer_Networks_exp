#include <iostream>
#include <map> //

#include "controller.hh"
#include "timestamp.hh"

using namespace std;

/* Default constructor */
Controller::Controller( const bool debug )
  : debug_( debug ), the_window_size(1), ssthresh(16), status(CCStatus::SLOW_START),
    //构造函数加入窗口大小值的构造（任务三）//构造函数中加入门限值的构造（任务4）//构造函数中加入状态量的构造（任务4）
    last_acked_num(UINT64_MAX), map_sequence_time(), 
    //构造函数中加入最后一次接收到1的ACK的序列号的初始化（任务3.2）（任务4） //构造函数初始化发送端发送数据包时的序列号和发送时间（任务3.3）
    estimated_rtt(UINT64_MAX), dev_rtt(0), RTO(UINT64_MAX), current_time(UINT64_MAX)
    //构造函数中加入estimated_rtt, dev_rtt, RTO, current_time的构造与初始化（任务4）
{}

/* Get current window size, in datagrams */
unsigned int Controller::window_size()
{
  /* Default: fixed window size of 100 outstanding datagrams */
  
  //在结构体中加入窗口大小值，以便修改（任务三）
  //unsigned int the_window_size = 50;

  if ( debug_ ) {
    cerr << "At time " << timestamp_ms()
	 << " window size is " << the_window_size << endl;
  }

  return the_window_size;
}

/* A datagram was sent */
void Controller::datagram_was_sent( const uint64_t sequence_number,
				    /* of the sent datagram */
				    const uint64_t send_timestamp,
                                    /* in milliseconds */
				    const bool after_timeout
				    /* datagram was sent because of a timeout */ )
{
  /* Default: take no action */
  if ( debug_ ) {
    cerr << "At time " << send_timestamp
	 << " sent datagram " << sequence_number << " (timeout = " << after_timeout << ")\n";
  }

  //发送端构造数据包时记录该序列号和对应发送时间（任务3.3）
  //map_sequence_time[sequence_number] = send_timestamp;

  //加入是否超时的判断（任务三）
  //if(after_timeout)
  //{
  //  the_window_size /= 2;//窗口大小值减小到原来的一半（任务三）
  //  cout << "At time " << send_timestamp
  //       << " sent datagram " << sequence_number << " (timeout = " << after_timeout << ")"
  //       << " new window size: " << the_window_size << endl;
  //}

  //加入是否超时的判断，若超时，则门限值变为当前窗口大小的一半，窗口大小回归1，状态量变为慢启动（任务4）
  if(after_timeout){
    ssthresh = the_window_size / 2;
    if(ssthresh < 2)
      ssthresh = 2;
    
    the_window_size = 1;
    status = CCStatus::SLOW_START;

    //输出超时后，新的窗口大小和门限值（任务4）
    cout << "At time " << send_timestamp
         << " sent datagram " << sequence_number << " (timeout = " << after_timeout << ")"
         << " new window size: " << the_window_size << " new ssthresh: " << ssthresh << " new status: " << status << endl;
  }

}

/* An ack was received */
void Controller::ack_received( const uint64_t sequence_number_acked,
			       /* what sequence number was acknowledged */
			       const uint64_t send_timestamp_acked,
			       /* when the acknowledged datagram was sent (sender's clock) */
			       const uint64_t recv_timestamp_acked,
			       /* when the acknowledged datagram was received (receiver's clock)*/
			       const uint64_t timestamp_ack_received)
                               /* when the ack was received (by sender) */
                               //const uint64_t SACK_left,
                               //
                               //const uint64_t SACK_right )
                               //
{
  /* Default: take no action */

  if ( debug_ ) {
    cerr << "At time " << timestamp_ack_received
	 << " received ack for datagram " << sequence_number_acked
	 << " (send @ time " << send_timestamp_acked
	 << ", received @ time " << recv_timestamp_acked << " by receiver's clock)"
	 << endl;
  }
  // 打印ACK序列号（任务二）
  //cout << "num_acked: " << sequence_number_acked << endl;

  //打印正常收到ACK的时间和ACK序列号及其他具体信息（任务三）
  //cout << "At time " << timestamp_ack_received
  //     << " received ack for datagram " << sequence_number_acked
  //     << " (send @ time " << send_timestamp_acked
  //     << ", received @ time " << recv_timestamp_acked << " by receiver's clock)"
  //     << endl;

  //在发送端接收到ACK时，判断本次ACK的序列号是否与上一次相同，若相同即收到重复ACK（任务3.2）（任务3.3）
  //if(last_acked_num == sequence_number_acked)
  //  cout << "get the same ACK, the sequence number: " << sequence_number_acked << " SACK_left: " << SACK_left << " SACK_right: " << SACK_right << endl;
  //else
  //  last_acked_num = sequence_number_acked;
   
  //对于小于接收端应该接收的数据包序列号的序列号，将其和对应的发送时间从map里移除（任务3.3）
  //for(auto it = map_sequence_time.begin(); it != map_sequence_time.end(); ) {
  //  if ( it -> first <= sequence_number_acked )
  //    it = map_sequence_time.erase( it );  
  //  else
  //    ++ it;
  //}

  //对于接收端已经接收到的SACK块中的序列号，将其和对应的发送时间从map里移除（任务3.3）
  //if(SACK_left != uint64_t(-1) && SACK_right != uint64_t(-1)) {
  //  for(uint64_t SACK_item = SACK_left; SACK_item < SACK_right; SACK_item ++) {
  //    for(auto it = map_sequence_time.begin(); it != map_sequence_time.end(); ) {
  //      if ( it -> first == SACK_item)
  //       it = map_sequence_time.erase( it );  
  //      else
  //        ++ it;
  //    }
  //  }
  //}

  //对于map中剩下未移除的序列号，判断其发送时间与上一次数据包的发送时间差值是否大于阈值时间，若大于则进行重发（任务3.3）
  //const uint64_t rack_threshold = 1000;
  //uint64_t reference_time = send_timestamp_acked;
  //for(const auto& serie : map_sequence_time){
  //  uint64_t map_sequence = serie.first;
  //  uint64_t map_time = serie.second;
  //  if(reference_time > map_time && ( reference_time - map_time ) > rack_threshold) {
      //此处应该加入重发操作（任务3.3）

  //    cout << "RACK: datagram " << map_sequence << " sent at " << map_time << " may be lost.(reference time: " << reference_time << ")" << endl;
  //  }
  //}

  //计算当前收到ack的rtt（任务4）
  uint64_t sample_rtt = timestamp_ack_received - send_timestamp_acked;

  //计算当前收到ack的estimated_rtt（任务4）
  if (estimated_rtt == UINT64_MAX)
    estimated_rtt = sample_rtt;
  else
    estimated_rtt = 0.875 * estimated_rtt + 0.125 * sample_rtt;

  //计算当前收到ack的dev_rtt（任务4）
  dev_rtt = 0.75 * dev_rtt
          + 0.25 * std::abs( static_cast<int64_t>( sample_rtt - estimated_rtt ) );

  //借用任务3.2中加入的last_acked_num，以判断此次收到的ack是否是上次收到的ack+1, 加入是否丢包的判断，若丢包，则门限值变为当前窗口大小的一半，窗口大小回归1，状态量变为慢启动（任务4）
  if(sequence_number_acked != last_acked_num + 1) {
    ssthresh = the_window_size / 2;
    if(ssthresh < 2)
      ssthresh = 2;
    the_window_size = 1;
    status = CCStatus::SLOW_START;

    cout << "datagram " << sequence_number_acked << " sent at " << send_timestamp_acked 
         << " was sent before the expected one " << last_acked_num + 1 
         << "(maybe network package lost) " 
         << "new window size: " << the_window_size << " new ssthresh: " << ssthresh << " the status: " << status << endl;
  }
  //若未丢包，输出正常接受ack时的参考输出（任务4）
  else
    cout << "datagram " << sequence_number_acked << " sent at " << send_timestamp_acked
         << " was received. "
         << "new window size: " << the_window_size << " new ssthresh: " << ssthresh << " the status: " << status << endl;

  //加入controller正在处于慢启动状态还是拥塞避免状态的判断（任务4）
  if(status == CCStatus::SLOW_START){
    the_window_size++;
    //若当前窗口大小等于门限值，则状态量变为拥塞避免（任务4）
    if(the_window_size == ssthresh){
      status = CCStatus::AVOID_CONGESTION;
      current_time = timestamp_ack_received;
    }
  }
  else {
    //controller若处于拥塞避免状态，则窗口大小线性提升（任务4）
    if(timestamp_ack_received >= current_time + estimated_rtt) {
      the_window_size ++;
      current_time = timestamp_ack_received;  
    }
  }

  //更新last_acked_num（任务4）
  last_acked_num = sequence_number_acked;

}

/* How long to wait (in milliseconds) if there are no acks
   before sending one more datagram */
unsigned int Controller::timeout_ms()
{
  //当estimated_rtt为初始值时，设RTO为1000,否则按照公式计算RTO（任务4）
  if(estimated_rtt == UINT64_MAX)
    RTO = 1000;
  else
    RTO = estimated_rtt + 4 * dev_rtt;

  //返回RTO（任务4）
  return RTO;

}