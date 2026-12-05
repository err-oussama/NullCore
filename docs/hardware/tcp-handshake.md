
client_ISN = rand_u32                               server_ISN = rand_u32

## Handchake

Client  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>  Server
                flag        = SYN
                seq_n       = client_ISN
                ack_n       = 0
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None


Client  <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<  Server 
                flag        = SYN | ACK
                seq_n       = server_ISN
                ack_n       = client_seq_n + 1
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None


Client  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>  Server
                flag        = ACK 
                seq_n       = client_ISN + 1
                ack_n       = server_seq_n + 1
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None



## Closing the connection

Client  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>  Server
                flag        = FIN
                seq_n       = old_client_seq_n + 1 
                ack_n       = server_seq_n + 1
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None

Client  <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<  Server 
                flag        = ACK | FIN
                seq_n       = old_server_seq_n + 1
                ack_n       = client_seq_n + 1
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None

Client  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>  Server
                flag        = ACK
                seq_n       = old_client_seq_n + 1 
                ack_n       = server_seq_n + 1
                data_offset = 5
                window      = free_buffer_space
                checksum    = TCP_segment_checksum
                urgent_ptr  = 0  
                payload     = None

