/* simple UDP receiver that acknowledges every datagram */

#include <cstdlib>
#include <iostream>
#include <set> //

#include "socket.hh"
#include "contest_message.hh"

using namespace std;

int main( int argc, char *argv[] )
{
   /* check the command-line arguments */
  if ( argc < 1 ) { /* for sticklers */
    abort();
  }

  if ( argc != 2 ) {
    cerr << "Usage: " << argv[ 0 ] << " PORT" << endl;
    return EXIT_FAILURE;
  }

  /* create UDP socket for incoming datagrams */
  UDPSocket socket;

  /* turn on timestamps on receipt */
  socket.set_timestamps();

  /* "bind" the socket to the user-specified local port number */
  socket.bind( Address( "::0", argv[ 1 ] ) );

  cerr << "Listening on " << socket.local_address().to_string() << endl;

  uint64_t sequence_number = 0;

  //设置初始计数值和发送ACK前的指定报文数量（任务二）
  //int received_count = 0;
  //const int threshold = 2; 

  //设置接收端应该回复ACK的序列号（任务3.2）（任务3.3）
  uint64_t should_ack_num = 0;

  //设置收到的超出序列外的数据包的序列号set（任务3.3）
  set<uint64_t> out_of_order_sequence;

  /* Loop and acknowledge every incoming datagram back to its source */
  while ( true ) {
    const UDPSocket::received_datagram recd = socket.recv();
    ContestMessage message = recd.payload;

    // 打印新添加的报文类型元数据（任务一）
    // cout << "Received message type: " << message.header.message_type << endl;

    //设置接受到报文数值增加1（任务二）
    //received_count++;

    //报文计数值达到指定报文数量（任务二）
    //if (received_count >= threshold) {
 
    //输出正常接受端接受数据包时的输出（任务3.2）
    cout << "get datagram, the sequence: " << message.header.sequence_number << endl;

    /* assemble the acknowledgment */
    message.transform_into_ack( sequence_number++, recd.timestamp );

    //判断接收端收到的数据包是否是应该受到的数据包（任务3.2）
    //if(message.header.ack_sequence_number != should_ack_num)
    //  message.header.ack_sequence_number = should_ack_num - 1;
    //else
    //  should_ack_num++;

    //判断数据包的序列号是否是应该受到的数据包，不是时将该数据包序列号加载到set中（任务3.3）
    if(message.header.ack_sequence_number == should_ack_num) {
      should_ack_num ++;
      while(!out_of_order_sequence.empty() && *out_of_order_sequence.begin() == should_ack_num){
        out_of_order_sequence.erase(out_of_order_sequence.begin());
        should_ack_num ++;
      }
    }
    else if(message.header.ack_sequence_number > should_ack_num){
      out_of_order_sequence.insert(message.header.ack_sequence_number);
      message.header.ack_sequence_number = should_ack_num - 1;
    }

    //加载ACK中的SACK块（任务3.3）
    if(!out_of_order_sequence.empty()){
      uint64_t sack_left = *out_of_order_sequence.begin();
      uint64_t sack_right = sack_left + 1;
      auto it = out_of_order_sequence.begin();
      ++ it;
      while(it != out_of_order_sequence.end() && *it == sack_right){
        sack_right ++;
        ++ it;
      }
      
      message.header.SACK_left = sack_left;
      message.header.SACK_right = sack_right;
    }

    /* timestamp the ack just before sending */
    message.set_send_timestamp();

    /* send the ack */
    socket.sendto( recd.source_address, message.to_string() );

    //重置报文计数值（任务二）
    //received_count = 0;
    //}
  }

  return EXIT_SUCCESS;
}
