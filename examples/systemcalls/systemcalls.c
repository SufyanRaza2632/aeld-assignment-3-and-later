#include <stdlib.h>   
#include <string.h>   
#include "systemcalls.h"
#include <syslog.h>
#include <errno.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
/**
 * @param cmd the command to execute with system()
 * @return true if the command in @param cmd was executed
 *   successfully using the system() call, false if an error occurred,
 *   either in invocation of the system() call, or if a non-zero return
 *   value was returned by the command issued in @param cmd.
*/
bool do_system(const char *cmd)
{

/*
 * TODO  add your code here
 *  Call the system() function with the command set in the cmd
 *   and return a boolean true if the system() call completed with success
 *   or false() if it returned a failure
*/
    if (cmd == NULL)
    {
    	syslog(LOG_ERR, "do_system: cmd is NULL");
        return false;
    }

    int status = system(cmd);

    if (status == -1)
    {
	syslog(LOG_ERR, "do_system : system( %s) failed %s", cmd , strerror(errno));
	return false;
    }
    if (status == 0 )
    {
	return true;
    }
    else
    {
	/*the upper 8 bits of status hold the exit status so shift the status 8 bits and mask it just to be sure  */
	syslog(LOG_ERR, "do_system : system(%s) failed with exit code %d",cmd,((status>>8)& 0xff)); 
 	return false;
    }


}

/**
* @param count -The numbers of variables passed to the function. The variables are command to execute.
*   followed by arguments to pass to the command
*   Since exec() does not perform path expansion, the command to execute needs
*   to be an absolute path.
* @param ... - A list of 1 or more arguments after the @param count argument.
*   The first is always the full path to the command to execute with execv()
*   The remaining arguments are a list of arguments to pass to the command in execv()
* @return true if the command @param ... with arguments @param arguments were executed successfully
*   using the execv() call, false if an error occurred, either in invocation of the
*   fork, waitpid, or execv() command, or if a non-zero return value was returned
*   by the command issued in @param arguments with the specified arguments.
*/

bool do_exec(int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];

    va_end(args);
/*
 * TODO:
 *   Execute a system command by calling fork, execv(),
 *   and wait instead of system (see LSP page 161).
 *   Use the command[0] as the full path to the command to execute
 *   (first argument to execv), and use the remaining arguments
 *   as second argument to the execv() command.
 *
*/


    pid_t pid = fork();
    if (pid == -1)
    {
        syslog(LOG_ERR, "do_exec : fork() failed %s " ,strerror(errno));
	return false;
    }
    else if (pid > 0)
    {
        /* parent process */
        int wstatus;
        pid_t wait_status = waitpid (pid ,&wstatus, 0);
	if (wait_status == -1)
	{
		syslog(LOG_ERR,"do_exec : waitpid()  failed %s",strerror(errno));
		return false;
	}
       if(WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0)
       		return true;
       
       if (WIFEXITED(wstatus))
		syslog(LOG_ERR,"do_exec :waitpid() failed %d ",WEXITSTATUS(wstatus));
	
	
       if(WIFSIGNALED(wstatus))
       		syslog(LOG_ERR,"do_exec :waitpid() failed %d ",WTERMSIG(wstatus));
	
	return false;
    }
    else if (!pid)
    {
        /* child process*/
        int execv_status = execv(command[0],command);
        if (execv_status == -1)
        {
        	syslog(LOG_ERR, "do_exec : execv(%s,argv) failed : %s",command[0],strerror(errno));
	}
	_exit(1);
    }


    return false;
}

/**
* @param outputfile - The full path to the file to write with command output.
*   This file wi ll be closed at completion of the function call.
* All other parameters, see do_exec above
*/
bool do_exec_redirect(const char *outputfile, int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];

    va_end(args);
/*
 * TODO
 *   Call execv, but first using https://stackoverflow.com/a/13784315/1446624 as a refernce,
 *   redirect standard out to a file specified by outputfile.
 *   The rest of the behaviour is same as do_exec()
 *
*/

    int fd = open(outputfile ,O_WRONLY|O_TRUNC|O_CREAT, 0644);
    if(fd < 0)
    {
	syslog(LOG_ERR, "do_exec_redirect: open failed %s",strerror(errno));
    	return false; 
    }
    fflush(stdout);	
    pid_t pid = fork();
    if(pid == -1) 
    {
	syslog(LOG_ERR, "do_exec_redirect(): fork() failed  %s ", strerror(errno));
	close(fd);
        return false;
    }
    else if(pid> 0)
    {
    	/*parent process*/
	close(fd);
        int wstatus;
        pid_t wait_status = waitpid(pid , &wstatus ,0);
        if (wait_status == -1) 
        {
		syslog(LOG_ERR, "do_exec_redirect: waitpid() failed %s",strerror(errno));
		return false;
        }
        if( (WEXITSTATUS(wstatus) == 0 )  && WIFEXITED(wstatus) )
	{
		return true;
	}
	
        if (WIFEXITED(wstatus))
                syslog(LOG_ERR,"do_exec :waitpid() failed %d ",WEXITSTATUS(wstatus));


       if(WIFSIGNALED(wstatus))
                syslog(LOG_ERR,"do_exec :waitpid() failed %d ",WTERMSIG(wstatus));

        return false;
    }
    else if (!pid)
    {
        /* child process*/
   	int fd_dup =  dup2(fd,1);
	if(fd_dup  < 0)
	{
		syslog(LOG_ERR,"do_exec_redirect : dup2() failed %s ",strerror(errno));
		_exit(1);
	}
        close(fd);
        int execv_status = execv(command[0],command);
        if (execv_status == -1)
        {
                syslog(LOG_ERR, "do_exec : execv(%s,argv) failed : %s",command[0],strerror(errno));
        }
        _exit(1);
    }

    return false;
}
