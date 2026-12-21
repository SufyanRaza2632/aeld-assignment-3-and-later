#include <stdio.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>
#include <syslog.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h> 
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main()
{
	int fd = socket(AF_INET, SOCK_STREAM,0);
	if (fd == -1)
	{
		syslog(LOG_ERR,"main():socket() failed %s",strerror(errno));
		return  -1;
	}
	struct sockaddr_in addr_uncast;
	memset(&addr_uncast, 0,sizeof(addr_uncast));

	addr_uncast.sin_family =AF_INET;
        addr_uncast.sin_port = htons(9000);
        addr_uncast.sin_addr.s_addr = htonl(INADDR_ANY);
	struct sockaddr* addr = (struct sockaddr*)&addr_uncast;

	int status = bind(fd , addr, sizeof(struct sockaddr));

	if ( status == -1)
	{
		syslog(LOG_ERR,"main():bind() failed %s",strerror(errno));
		return -1;
	}

	status = listen(fd, 128);
	if ( status == -1)
        {
                syslog(LOG_ERR,"main():listen() failed %s",strerror(errno));
                return -1;
        }

	struct sockaddr_in  connection_addr;

	socklen_t sock_len =(socklen_t) sizeof(connection_addr);
	int connection_fd = accept(fd,(struct sockaddr*)&connection_addr,(socklen_t*)&sock_len);

        if (connection_fd == -1)
        {
                syslog(LOG_ERR,"main():accept() failed %s",strerror(errno));
                return -1;
        }

 	char client_ip[INET_ADDRSTRLEN];

 	if (inet_ntop(AF_INET,&connection_addr.sin_addr, client_ip,sizeof(client_ip)) == NULL)
	{
		syslog(LOG_ERR,"main() : inet_ntop() failed %s",strerror(errno));

	}
	else
	{
		syslog(LOG_INFO, "Accepted connection from %s", client_ip);
	}

	int recv_fd = open("/tmp/var/aesdsocketdata" , O_WRONLY | O_CREAT | O_APPEND", 0644) ;
	if (recv_fd == -1)
        {
                syslog(LOG_ERR,"main():open() failed %s",strerror(errno));
                return -1;
        }

	int recv_capacity = 256;
	char* buff = malloc(recv_capacity);
	ssize_t byte_count = 0;

        if (buff == NULL)
	{
		syslog(LOG_ERR,"main():malloc() failed %s",strerror(errno));
                return -1;

	}
	while(1)
	{

		ssize_t recv_status = recv(connection_fd, buff, capacity - byte_count, 0);
		if (recv_status == -1)
	        {
                	syslog(LOG_ERR,"main():recv() failed %s",strerror(errno));
                	return -1;
        	}
		byte_count = byte_count + recv_status;
		char* newline_srch_ptr = strchr((const char *)buff, '\n');
		if (newline_search_ptr != NULL)
		{
			
		}
	}
	 syslog(LOG_INFO, "Here nothing happened");


	return 0;


}
