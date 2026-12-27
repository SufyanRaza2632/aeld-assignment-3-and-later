/*
 * aesdsocket.c - AESD assignment 5 socket server
 *
 * Remaining work is marked with "TODO".
 */

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <syslog.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* Configuration                                                       */
/* ------------------------------------------------------------------ */

#define SERVER_PORT        9000
#define LISTEN_BACKLOG     128
#define RECV_BUFFER_START  256
#define DATA_FILE_PATH     "/var/tmp/aesdsocketdata"

/* ------------------------------------------------------------------ */
/* Signal handling                                                     */
/* ------------------------------------------------------------------ */

static volatile sig_atomic_t shutdown_requested = 0;

static void on_shutdown(int signo)
{
	(void)signo;
	shutdown_requested = 1;
}

static int setup_signal_handlers(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_shutdown;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if (sigaction(SIGINT, &sa, NULL) == -1) {
		syslog(LOG_ERR, "setup_signal_handlers(): sigaction(SIGINT) failed: %m");
		return -1;
	}
	if (sigaction(SIGTERM, &sa, NULL) == -1) {
		syslog(LOG_ERR, "setup_signal_handlers(): sigaction(SIGTERM) failed: %m");
		return -1;
	}
	
	sa.sa_handler = SIG_IGN;
	if (sigaction(SIGPIPE, &sa, NULL) == -1) {
		syslog(LOG_ERR, "setup_signal_handlers(): sigaction(SIGPIPE) failed: %m");
		return -1;
	}

	return 0;
}

/* ------------------------------------------------------------------ */
/* Socket setup                                                        */
/* ------------------------------------------------------------------ */

/* Returns the listening socket fd, or -1 on error. */
static int create_listen_socket(uint16_t port)
{
	struct sockaddr_in server_addr;
	int listen_fd;
	int reuse = 1;

	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd == -1) {
		syslog(LOG_ERR, "create_listen_socket(): socket() failed: %m");
		return -1;
	}

	if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
	               &reuse, sizeof(reuse)) == -1) {
		syslog(LOG_ERR, "create_listen_socket(): setsockopt() failed: %m");
		close(listen_fd);
		return -1;
	}

	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family      = AF_INET;
	server_addr.sin_port        = htons(port);
	server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

	if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
		syslog(LOG_ERR, "create_listen_socket(): bind() failed: %m");
		close(listen_fd);
		return -1;
	}

	if (listen(listen_fd, LISTEN_BACKLOG) == -1) {
		syslog(LOG_ERR, "create_listen_socket(): listen() failed: %m");
		close(listen_fd);
		return -1;
	}

	return listen_fd;
}

/*
 * Accepts one client. Writes the client's IP as text into client_ip.
 * Returns the connected fd, or -1 on error or when interrupted by a
 * signal (the caller checks shutdown_requested to tell them apart).
 */
static int accept_client(int listen_fd, char *client_ip, size_t client_ip_len)
{
	struct sockaddr_in client_addr;
	socklen_t addr_len = sizeof(client_addr);
	int client_fd;

	client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &addr_len);
	if (client_fd == -1) {
		/* EINTR: interrupted by a signal, not a real error */
		if (errno != EINTR)
			syslog(LOG_ERR, "accept_client(): accept() failed: %m");
		return -1;
	}

	if (inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, client_ip_len) == NULL) {
		syslog(LOG_ERR, "accept_client(): inet_ntop() failed: %m");
	} else {
		syslog(LOG_INFO, "Accepted connection from %s", client_ip);
	}

	return client_fd;
}

/* ------------------------------------------------------------------ */
/* File handling                                                       */
/* ------------------------------------------------------------------ */

/* Opens (or creates) the data file for appending. Returns fd or -1. */
static int open_data_file(const char *path)
{
	int file_fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);

	if (file_fd == -1)
		syslog(LOG_ERR, "open_data_file(): open() failed: %m");

	return file_fd;
}

/* Writes all len bytes from buf to fd. Returns 0 on success, -1 on error. */
static int write_all(int fd, const char *buf, size_t len)
{
	while (len > 0) {
		ssize_t written = write(fd, buf, len);
		if (written == -1) {
			if (errno == EINTR)
				continue;	/* interrupted before writing: retry */
			syslog(LOG_ERR, "write_all(): write() failed: %m");
			return -1;
		}
		buf += written;		/* skip what was already written */
		len -= (size_t)written;
	}
	return 0;
}

/* ------------------------------------------------------------------ */
/* Send File 	                                                     */
/* ------------------------------------------------------------------ */

static int send_file(int fd, const char * Path)
{
	int return_file = open(Path, O_RDONLY );
	if (return_file == -1)
	{
		return -1;
	}
	int return_bytes = 1;
	while(return_bytes != 0)
	{
		char tmp_file_read[1024];
	        return_bytes = read(return_file, tmp_file_read, sizeof(tmp_file_read));	
		if (return_bytes == -1)
		{
			close(return_file);
			return -1;
		}
		if (write_all(fd, tmp_file_read, return_bytes) == -1) 
		{
			close(return_file);
			return -1;
		}
			
	}
	
	close(return_file);
	return 0;
			
}

/* ------------------------------------------------------------------ */
/* Client handling                                                     */
/* ------------------------------------------------------------------ */

/*
 * Receives data from the client and appends each complete packet
 * (terminated by '\n') to the file.
 * Returns 0 on normal end (client closed or shutdown), -1 on error.
 */
static int handle_client(int client_fd, int file_fd)
{
	size_t recv_capacity = RECV_BUFFER_START;
	size_t byte_count = 0;
	char *buff;
	int ret = 0;

	buff = malloc(recv_capacity);
	if (buff == NULL) {
		syslog(LOG_ERR, "handle_client(): malloc() failed: %m");
		return -1;
	}
	buff[0] = '\0';

	while (!shutdown_requested) {
		/* Grow the buffer if it is full (keep 1 byte for '\0') */
		if (byte_count + 1 >= recv_capacity) {
			size_t new_capacity = recv_capacity * 2;
			char *tmp = realloc(buff, new_capacity);
			if (tmp == NULL) {
				/* Assignment allows discarding an over-length packet */
				syslog(LOG_ERR, "handle_client(): realloc() failed, discarding packet");
				byte_count = 0;
				buff[0] = '\0';
			} else {
				buff = tmp;
				recv_capacity = new_capacity;
			}
		}

		ssize_t received = recv(client_fd, buff + byte_count,
		                        recv_capacity - byte_count - 1, 0);
		if (received == -1) {
			if (errno == EINTR)
				continue;	/* loop condition checks shutdown_requested */
			syslog(LOG_ERR, "handle_client(): recv() failed: %m");
			ret = -1;
			break;
		}
		if (received == 0)
			break;			/* client closed the connection */

		byte_count += (size_t)received;
		buff[byte_count] = '\0';	/* buff is now a valid C string */

		/* Write every complete packet currently in the buffer */
		char *newline;
		while ((newline = strchr(buff, '\n')) != NULL) {
			size_t packet_len = (size_t)(newline - buff) + 1;

			if (write_all(file_fd, buff, packet_len) == -1) {
				ret =-1;
				break;
						
			}
		
			if (send_file(client_fd, DATA_FILE_PATH) == -1) {
				ret = -1;
				break;
				
			}
			size_t remaining = byte_count - packet_len;
			memmove(buff, newline + 1, remaining + 1);	/* +1 also moves the '\0' */
			byte_count = remaining;
		}
		if (ret == -1)
			break;			/* leave the receive loop too */
	}

	free(buff);
	return ret;
}
/* Daemon mode */
static int daemon_mode_init(void)
{
	pid_t pid = fork();
	if (pid == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): fork() failed: %m");
		return -1 ;
	}
	if (pid > 0)
	{
		_exit (0);	
	}
	
	pid = setsid();
	if( pid == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): setsid() failed: %m");
		return -1;
	}
	
	int ret = chdir("/");
	if (ret == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): chdir() failed: %m");
		return -1;
	}
	int fd = open("/dev/null" ,O_RDWR);
	if (fd == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): open() failed: %m");
		return -1;
	}
	ret = dup2( fd, 2);
	if (ret == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): dup2() failed: %m");
		return -1;
	}
	ret = dup2(fd,1);
	if (ret == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): dup2() failed: %m");
		return -1;
	}
	ret = dup2(fd,0);
	if (ret == -1)
	{
		syslog(LOG_ERR, "daemon_mode_init(): dup2() failed: %m");
		return -1;
	}
	if (fd > STDERR_FILENO)
		close(fd);
	return 0;
}	

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(int argc ,char * argv[])
{
	char client_ip[INET_ADDRSTRLEN];
	int listen_fd = -1;
	int client_fd = -1;
	int file_fd   = -1;
	int ret = 0;
	int daemon_mode = 0;
	
	if ((argc == 2) && (!(strcmp(argv[1],"-d"))))
	{

		daemon_mode =1;
	}
	

	openlog("aesdsocket", LOG_PID, LOG_USER);

	if (setup_signal_handlers() == -1) {
		ret = -1;
		goto cleanup;
	}

	listen_fd = create_listen_socket(SERVER_PORT);
	if (listen_fd == -1) {
		ret = -1;
		goto cleanup;
	}
	
	if (daemon_mode)
	{
		int ret_daemon_mode = daemon_mode_init();
		if (ret_daemon_mode == -1)
		{
			ret = -1;
			goto cleanup;
		}
	}
	file_fd = open_data_file(DATA_FILE_PATH);


	if (file_fd == -1) {
		ret = -1;
		goto cleanup;
	}

	while (!shutdown_requested)
	{
		client_fd = accept_client(listen_fd, client_ip, sizeof(client_ip));
		if (client_fd == -1) {
			/* Signal during accept() is a normal shutdown, anything else an error */
			if (!shutdown_requested)
				ret = -1;
			break;
		}


		handle_client(client_fd, file_fd);			

		syslog(LOG_INFO, "Closed connection from %s", client_ip);
		close(client_fd);
		client_fd = -1;
	}	

cleanup:
	if (shutdown_requested)
		syslog(LOG_INFO, "Caught signal, exiting");
	if (file_fd != -1)
		close(file_fd);
	if (client_fd != -1)
		close(client_fd);
	if (listen_fd != -1)
		close(listen_fd);
	
	if (shutdown_requested)
		unlink(DATA_FILE_PATH);
	closelog();
	return ret;
}

