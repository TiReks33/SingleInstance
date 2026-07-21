#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <pwd.h>

#include "count_time.h"
#include "strings_vector.h"
#include "split_with_backslash.h"
#include "trim_after_non_esc_spc.h"


// Linux/POSIX


#define SI_IPC_VER_ "SingleInstance IPC[v0.89p]"
#define READER_WAIT_SEC_ 1.00 // 1 sec timeout


char * get_ext_prog_log_fpath(char **);
void log_to_file(char const *);

// takes non-const vector object because need to add 'NULL' to Posix's execvp(..)
Bool external_program_fork_call(strings_vector * ext_prog_args_vect__)
{
    printf("external_program_fork_call() BEGIN\n");
    fflush(stdout);

    pid_t pid = fork();
    if(pid == -1){
        
        fprintf(stderr, "fork() failed!\n");
        fprintf(stderr, "ERROR getting child process : %d\n", errno);
        fprintf(stderr, "Error descr. : '%s'\n", strerror(errno));
        return False;
    
    } else if(pid == 0){
        
        // child proc
        
        char * childLogFilePath = NULL;
        
        log_to_file(get_ext_prog_log_fpath(&childLogFilePath));
        
        free(childLogFilePath);

        //printf("child-specific code-block begin\n");
        //fflush(stdout);
        
        // add 'NULL-terminator' for args in vector (for exec* call)
        sv_push_back(ext_prog_args_vect__, NULL);

        int exec_res = execvp(sv_get(ext_prog_args_vect__, 0), (char * const *)sv_data(ext_prog_args_vect__));
        
        // remove 'NULL-terminator'
        sv_pop_back(ext_prog_args_vect__);

        if(exec_res == -1){
            fprintf(stderr, "execvp(..) failed!\n");
            fprintf(stderr, "ERROR of external execution : %d\n", errno);
            fprintf(stderr, "Error descr. : '%s'\n", strerror(errno));
            exit(1);
        }

        //printf("child-specific code-block end\n");
        //fflush(stdout);

        exit(0);

    } else{

        //parent proc
        
        //printf("parent-specific code-block begin\n");
        printf("child pid: %d;\n", pid);
        fflush(stdout);
 
        printf("wait for child..\n");
        fflush(stdout);

        wait(NULL);
        
        //printf("parent-specific code-block end\n");
        //fflush(stdout);
    }    

    printf("external_program_fork_call() END\n");
    fflush(stdout);

    return True;
}

char * get_unique_fpath(char const * dir_path 
                        ,char const * unique_part_of_fname 
                        ,char const * fname_suffix
                        ,Bool isHiddenFile
                        ,char ** outp
                        )
{

    char const * clear_unique_part = NULL;

    // clear unique part from path slashes..
    char const * lastSlash = strrchr(unique_part_of_fname, '/');
    if(lastSlash != NULL)
    {
        clear_unique_part = lastSlash + 1;
    }
    else
    {
        clear_unique_part = unique_part_of_fname;
    }

    char * hidden_tmp_s = NULL;
    if(isHiddenFile)
    {
        hidden_tmp_s = malloc(sizeof(char) * (strlen(clear_unique_part) + 2)); // reserve memory for dot symbol
        
        hidden_tmp_s[0] = '\0';
        strcat(hidden_tmp_s, ".");
        strcat(hidden_tmp_s, clear_unique_part);
        
        clear_unique_part = hidden_tmp_s;
    }

    char * tmp_res_str = (char*) malloc(sizeof(char) * (
             strlen(dir_path) +
             strlen(clear_unique_part) +
             strlen(fname_suffix) + 1)
             );
    tmp_res_str[0] = '\0';

    strcat(tmp_res_str, dir_path);
    strcat(tmp_res_str, clear_unique_part);
    strcat(tmp_res_str, fname_suffix);

    if(outp)
        *outp = tmp_res_str;

    free(hidden_tmp_s);

    return tmp_res_str;
}

char * get_pid_fpath(char const * unique_part_of_fname, char ** outp)
{
    return get_unique_fpath("/tmp/", unique_part_of_fname, "_singleinst.pid", False, outp);
}


char * get_fifo_fpath(char const * unique_part_of_fname, char ** outp)
{
    return get_unique_fpath("/tmp/", unique_part_of_fname, "_singleinst.fifo", False, outp);
}

char * get_home_fpath(char const * filename__, char ** outp)
{
   
    const char *home_dir = NULL;

    if ((home_dir = getenv("HOME")) == NULL) {
        home_dir = getpwuid(getuid())->pw_dir;
    }

    char const * log_name = filename__;//"singleinst.log";

    char * log_path = (char *) malloc(sizeof(char) * (strlen(home_dir) + strlen(log_name) + 2));
    log_path[0] = '\0';

    strcat(log_path, home_dir);
    strcat(log_path, "/");
    strcat(log_path, log_name);

    if(outp)
        *outp = log_path;

    return log_path;
}

char * get_log_fpath(char ** outp)
{
    // get main process (parent) log path
    return get_home_fpath("singleinst.log", outp);
}

char * get_ext_prog_log_fpath(char ** outp)
{
    // get external program (fork(..) + exec(..) child) log path
    return get_home_fpath("singleinst_ext_prog.log", outp);
}

void log_to_file(char const * log_file_path__)
{
    // redirect standard streams to specified file

    freopen(log_file_path__, "w", stdout);

    freopen(log_file_path__, "w", stderr);
}


int main(int argc, char * argv[])
{

    if(argc < 3){

        printf("\n***\n"SI_IPC_VER_"\n***\n\n");
        
        printf("Arguments: 1) external program path (shared between pipe's reader and writers" \
    " processes), 2) single argument to external program (unique per each" \
        " process) to write in IPC pipe (4ex., path to document/picture).\n\nPlease note: 'external" \
        " program path' argument have unique (different from other args) backslash ('\\') string parsing logic, supporting explicit space escaping in paths." \
        " This means that you may provide some (non uniques per processes) flags to" \
        " external program path string; for this you must include them together with program" \
        " path in one single string, such as:\n\n\"/some path/to/single instance IPC.exe\" \"/some\\\\ path/to/external\\\\ program   argument\\\\ 1\\\\ to\\\\ external\\\\ program   argument\\\\ 2\\\\ to\\\\ external\\\\ program\"   \"IPC argument for write to pipe\".\n\nHere are some examples:" \
        " \n\n1) *Reader* > \"/home/user/some dir/single_instance\" \"/home/user/some\\\\ dir/gimp-2.10 --new-instance\" \"/home/user/Pictures/Thumb-Icon-RGB-BRC-Site-300.svg\"" \
        " \n  *Writer* > \"/home/user/some dir/single_instance\" \"/home/user/some\\\\ dir/gimp-2.10 --new-instance\" \"/home/user/Pictures/pngimg.com - plus_PNG103.png\";" \
        "\n\n2) *Reader* > \"/home/user/some dir/single_instance\" \"/bin/libreoffice --nologo\" \"/home/user/Documents/mib doc01.odt\"" \
        " \n  *Writer* > \"/home/user/some dir/single_instance\" \"/bin/libreoffice --nologo\" \"/home/user/Documents/law 2300 323fz.odt\".\n\nHave a good day!:)\n\n");

        char * logFilePath = NULL;
        char * extProgLogFilePath = NULL;
        
        printf("P.S. main process log: '%s', external program execution log: '%s'.\n", get_log_fpath(&logFilePath), get_ext_prog_log_fpath(&extProgLogFilePath));

        fflush(stdout);

        free(logFilePath);
        free(extProgLogFilePath);

        return 1;
    }

    // This is a "constant" argument, that not changes in other processes via pipe's r/w.
    char * extern_prog_name = argv[1];

    // 2) This is an argument for IPC that different per process (when calling other processes-writers), i.e. that args accumulated in reader after timeout.
    char * extern_prog_single_arg = argv[2];

    char * extern_prog_without_flags = trim_after_non_esc_spc(extern_prog_name, strlen(extern_prog_name), 0);

    char * pipe_file = get_fifo_fpath(extern_prog_without_flags, &pipe_file);
    char * pid_file = get_pid_fpath(extern_prog_without_flags, &pid_file);

    free(extern_prog_without_flags);

    // open file for lock (by parent, i.e. pipe's 'reader' process)
    int pid_fd = open(pid_file, O_CREAT | O_RDWR, 0666);

    if (pid_fd == -1) { 
        fprintf(stderr, "Cannot open file '%s' for lock. Error: %d, descr.: '%s'.\n", pid_file, errno, strerror(errno));
        return 1;
    }
    

    int pipe_fd = -1;
        
    int rc = flock(pid_fd, LOCK_EX | LOCK_NB);

    if(rc) {

        // second and other.. ("writer"/"client")

        if(EWOULDBLOCK == errno){
            
            printf("\n[I'm IPC's writer]\n");

            printf("\nWRITER-SPECIFIC PROGRAM START\n");

            fflush(stdout);
        }
        
        timespec timer = get_cur_time();

        for(;;)
        {
        
            pipe_fd = open(pipe_file, O_WRONLY | O_NONBLOCK);

            if(pipe_fd == -1)
            {
               printf("ERROR open fifo : %d\n", errno);
               printf("Error descr. : %s\n", strerror(errno));
               fflush(stdout);
            
            }
            else
            {
                printf("Pipe file ready!\n");
                fflush(stdout);
                break;
            }

            sleep_clock_ms(1);

            if(time_passed(timer) > READER_WAIT_SEC_)
            {
                printf("writer time passed (fifo open)..\n");
                fflush(stdout);
                exit(1);
            }

        }

        printf("Named pipe (fifo) successfully created.\n");

        char * str_to_send = extern_prog_single_arg;
        
        printf("Bytes number for write (exclude NULL-terminator): %d;\n", strlen(str_to_send));  

        printf("Message text: \"%s\";\n", str_to_send);


        struct flock fl = {
            .l_type   = F_WRLCK,  /* F_RDLCK, F_WRLCK, F_UNLCK      */
            .l_whence = SEEK_SET, /* SEEK_SET, SEEK_CUR, SEEK_END   */
            .l_start  = 0,        /* Offset from l_whence           */
            .l_len    = 0,        /* length, 0 = to EOF             */
            // .l_pid             /* PID holding lock; F_RDLCK only */
        };

        for(;;)
        {

            if(fcntl(pipe_fd, F_SETLKW, &fl) == -1){

                sleep_clock_ms(100);

                if(time_passed(timer) > READER_WAIT_SEC_)
                {
                    printf("writer time passed (fcntl lock flags set)..\n");
                    fflush(stdout);
                    exit(1);
                }

                continue;
            }

            break; 
        }

        int write_res = write(pipe_fd, str_to_send, strlen(str_to_send) + 1);

        printf("Bytes written to pipe: %d;\n", write_res);
        
        if(write_res == -1){
            printf("ERROR write : %d\n", errno);
            printf("Error descr. : %s\n", strerror(errno));
            exit(1);
        }

        sleep_clock_ms(1);

        fl.l_type = F_UNLCK;
        fcntl(pipe_fd, F_SETLK, &fl);

        close(pipe_fd);

        printf("WRITER-SPECIFIC PROGRAM END..\n");
        fflush(stdout);

    } else {

        // first ("reader"/"server")

        char * logFilePath = get_log_fpath(NULL);

        // redirect standard streams to file for parent process (IPC's 'server'/'reader')
        log_to_file(logFilePath);//("/dev/null");

        //printf("Log file path: '%s';\n", logFilePath);

        free(logFilePath);

        printf("Platform pipe buffer quota: %d;\n", PIPE_BUF);

        printf("Pid (lock) file path: '%s';\n", pid_file);
        
        printf("IPC pipe file path: '%s';\n", pipe_file);


        printf("\n[I'm IPC's reader]\n");
        
        printf("\nREADER-SPECIFIC PROGRAM START\n");

        fflush(stdout);
               
        char pipe_buf [PIPE_BUF];
        
        strings_vector * svect = sv_init(&svect);

        // add external program path and its addditional flags splitted to vector (with non escaped whitespace separation)
        split_with_backslash(extern_prog_name, strlen(extern_prog_name), &svect);
        
        strings_vector * args_vect = sv_init(&args_vect);
        
        // add first single arg from reader
        sv_push_back(args_vect, extern_prog_single_arg);
    
        // if FIFO (named pipe) file not exists
        int pipe_create_res = mkfifo(pipe_file, 0666);

        if(pipe_create_res == -1)
        {
            printf("ERROR create pipe (fifo) : %d\n", errno);
            printf("Error descr. : %s\n", strerror(errno));
        } 
 
        printf("Let's wait for writers. Timer: %.2f seconds.\n", READER_WAIT_SEC_);

        timespec t1 = get_cur_time();

        Bool exit_for = False;

        // NAMED PIPE SERVER'S READ WRITERS CYCLE
        for(;;){
            
            // open, read, and display the message from the FIFO
            pipe_fd = open(pipe_file, O_RDONLY | O_NONBLOCK);

            for(;;)
            {

                int recv_data_status = read(pipe_fd, pipe_buf, PIPE_BUF);                

                if(recv_data_status > 0){
                    
                    char * new_message = pipe_buf; // strcpy?..
                    printf("Received new pipe message: '%s' (%d bytes amount);\n", new_message, strlen(new_message));
                    
                    // add other single arg/s from writer/s
                    sv_push_back(args_vect, new_message);
                    
                    close(pipe_fd);

                    break;
                }

                sleep_clock_ms(1);

                if(time_passed(t1) > READER_WAIT_SEC_){
                    printf("Time for read passed..\n");
                    fflush(stdout);
                    exit_for = True;
                    break;
                }

            }

            if(exit_for)
                break;

        }

        close(pipe_fd);

        // 'soft' remove the FIFO
        unlink(pipe_file);
        
        // unlock pid file (to allow other "reader" processes to run after this,
        // without need to exit current program)
        flock(pid_fd, LOCK_UN);

        // Let's ascii sort pipe inputs.;)
        sv_sort(args_vect, True); // ascii sort arguments for external program:)

        // move 'sub'-vector with pipe's received data to 'main' vector
        sv_move(svect, args_vect);

        sv_free(args_vect);

        printf("Pipe reader's accumulated arguments to exec fork call pass:\n");

        sv_print_nl(svect);

        fflush(stdout);

        if(!external_program_fork_call(svect))
            printf("External program call failed!\n");
        else
            printf("External program call finished successfully.\n");
 
        sv_free(svect);

        printf("READER-SPECIFIC PROGRAM END..\n");
        fflush(stdout);
 
    // end reader
    }

    // some shared code between reader && writers procs..
    printf("SHARED CODE BLOCK (CLEANING)..\n");
    fflush(stdout);

    free(pid_file);
    free(pipe_file);

    printf("PROGRAM'S WORK END..\n");
    fflush(stdout);

    return 0;
}



