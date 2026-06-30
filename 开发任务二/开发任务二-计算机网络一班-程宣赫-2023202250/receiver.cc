/* simple UDP receiver that acknowledges every datagram */

#include <cstdlib>
#include <iostream>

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

  //设置初始计数值和发送ACK前的指定报文数量
  int received_count = 0;
  const int threshold = 2; 

  /* Loop and acknowledge every incoming datagram back to its source */
  while ( true ) {
    const UDPSocket::received_datagram recd = socket.recv();
    ContestMessage message = recd.payload;

    // 打印新添加的报文类型元数据
    //cout << "Received message type: " << message.header.message_type << endl;
    
    //设置接受到报文数值增加1
    received_count++;
    
    //报文计数值达到指定报文数量
    if (received_count >= threshold) {
      /* assemble the acknowledgment */
      message.transform_into_ack( sequence_number++, recd.timestamp );

      /* timestamp the ack just before sending */
      message.set_send_timestamp();

      /* send the ack */
      socket.sendto( recd.source_address, message.to_string() );

      //重置报文计数值
      received_count = 0;
    }
  }

  return EXIT_SUCCESS;
}
