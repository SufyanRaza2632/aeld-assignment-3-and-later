#include <stdio.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>
#include <syslog.h>
#include <netinet/in.h>

int main()
{
	int fd = socket(AF_INET, SOCK_STREAM,0);
	if (fd == -1)
	{
		syslog(LOG_ERR,"main():socket() failed %s",strerror(errno));
		return  false;
	}
	struct sockaddr_in addr_uncast;
	memset(&addr_uncast, 0,sizeof(addr_uncast));
	addr_uncast.sa_family_t =AF_INET;
        addr_uncast.in_port_t = 9000;

	struct sockaddr* addr = struct sockaddr{
	int status = bind(fd ,


}
