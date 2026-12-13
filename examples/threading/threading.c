#include "threading.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <syslog.h>
#include <errno.h>
#include <string.h>

#define MS_TO_US_MULTIPLIER 1000
// Optional: use these functions to add debug or error prints to your application
//#define DEBUG_LOG(msg,...)
#define DEBUG_LOG(msg,...) printf("threading: " msg "\n" , ##__VA_ARGS__)
#define ERROR_LOG(msg,...) printf("threading ERROR: " msg "\n" , ##__VA_ARGS__)

void* threadfunc(void* thread_param)
{

    // TODO: wait, obtain mutex, wait, release mutex as described by thread_data structure
    // hint: use a cast like the one below to obtain thread arguments from your parameter
    //struct thread_data* thread_func_args = (struct thread_data *) thread_param;
    
    struct thread_data* thread_func_args = (struct thread_data*) thread_param;
    thread_func_args->thread_complete_success =false;

    int time_status = usleep( (thread_func_args->wait_to_obtain_ms) * MS_TO_US_MULTIPLIER );
    if (time_status != 0 )
    {
        
	ERROR_LOG( "threadfunc: usleep ()  Failed %s",strerror(errno));
	return (void*)thread_param;
    }

    int mutex_status = pthread_mutex_lock(thread_func_args->mutex);
    if (mutex_status != 0)
    {
	ERROR_LOG( "threadfunc: pthread_mutex_lock()   failed  error_code %d",mutex_status);
   	return (void*)thread_param;

    }
    time_status = usleep( (thread_func_args->wait_to_release_ms) * MS_TO_US_MULTIPLIER );
    if (time_status != 0 )
    {
        ERROR_LOG( "threadfunc: usleep ()  Failed %s",strerror(errno));
        DEBUG_LOG(" releasing mutex before leaving the thread because of failed usleep call");
        mutex_status = pthread_mutex_unlock(thread_func_args->mutex);
	return (void*)thread_param;

    }

    mutex_status = pthread_mutex_unlock(thread_func_args->mutex);
    if (mutex_status != 0)
    {
        ERROR_LOG( "threadfunc: pthread_mutex_unlock()   failed  error_code %d",mutex_status);
	return (void*)thread_param;

    }
    thread_func_args->thread_complete_success = true;


    return thread_param;
}


bool start_thread_obtaining_mutex(pthread_t *thread, pthread_mutex_t *mutex,int wait_to_obtain_ms, int wait_to_release_ms)
{
    /**
     * TODO: allocate memory for thread_data, setup mutex and wait arguments, pass thread_data to created thread
     * using threadfunc() as entry point.
     *
     * return true if successful.
     *
     * See implementation details in threading.h file comment block
     */

    struct thread_data* data = (struct thread_data*) malloc(sizeof(struct thread_data));
    if (data != NULL)
    {
        data->mutex = mutex;
    	data->wait_to_obtain_ms = wait_to_obtain_ms;
    	data->wait_to_release_ms = wait_to_release_ms;
    }
    else
    {
	return false;
    }
    int status = pthread_create(thread, NULL, (*threadfunc),data);

    if(status ==  0)
    {
	return true;
    }
    else
    {
	ERROR_LOG("start_thread_obtaining_mutex: pthread_create()  failed error code: %d" ,status);
   	free(data);
        return false; 
    }

}

