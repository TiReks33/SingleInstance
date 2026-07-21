#include <stdio.h>
#include "windows.h"

#include "count_time.h"
#include "strings_vector.h"
#include "split_with_backslash.h" 
#include "trim_after_non_esc_spc.h"


// WIN32


#define SI_IPC_VER_ "SingleInstance IPC[v0.89w]"

#define MAX_BUF_ 4096

#define READER_WAIT_SEC_ 1.00 // 1 sec timeout


char * get_ext_prog_log_fpath(char **);

//Returns the last Win32 error, in string format. Returns an empty string if there is no error.
void GetLastErrorAsString()
{   
    //Get the error message ID, if any.
    DWORD errorMessageID = GetLastError();
    if(errorMessageID == 0) {
        printf("No error message has been recorded.\n");
        fflush(stdout);
        return;
    }
    
    LPSTR messageBuffer = NULL;
    
    // Ask Win32 to give us the string version of that message ID.
    // The parameters we pass in, tell Win32 to create the buffer that holds the message for us (because we don't yet know how long the message string will be).
    /*size_t size =*/ FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                                 NULL, errorMessageID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPSTR)&messageBuffer, 0, NULL);

    fprintf(stderr, "Error message: %s\n", messageBuffer);
    fflush(stdout);

    // Free the Win32's string's buffer.
    LocalFree(messageBuffer);

    return;
}


Bool external_program_fork_call(strings_vector const * ext_prog_args_vect__)
{
    printf("external_program_fork_call() BEGIN\n");
    fflush(stdout);

    // concat string for 'CreateProcess(..)'

    size_t formatted_string_siz = 1, 
           cur_vect_siz = sv_size(ext_prog_args_vect__);
    
    for(size_t j = 0; j != cur_vect_siz; ++j){
        formatted_string_siz += (strlen(sv_get(ext_prog_args_vect__, j)) + 2);
        if((j + 1) != cur_vect_siz)
            formatted_string_siz++; // +1 for spaces between args
    }

    char * formatted_string = (char *) malloc(sizeof(char) * formatted_string_siz);

    // buffer initialization
    formatted_string[0] = '\0';

    // add ext. prog name
    strcat(formatted_string, "\"");
    strcat(formatted_string, sv_get(ext_prog_args_vect__, 0));
    strcat(formatted_string, "\" ");

    // add args
    for(size_t j = 1; j < cur_vect_siz; ++j){
        strcat(formatted_string, "\"");
        strcat(formatted_string, sv_get(ext_prog_args_vect__, j));
        strcat(formatted_string, "\"");
        if((j + 1) != cur_vect_siz)
            strcat(formatted_string, " ");
    }

    // get handle for external process log file (for pass to CreateProcess(..))
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    char * childLogFilePath = NULL;

    HANDLE h = CreateFile(get_ext_prog_log_fpath(&childLogFilePath),//"out.log",
        FILE_APPEND_DATA,
        FILE_SHARE_WRITE | FILE_SHARE_READ,
        &sa,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL );

    free(childLogFilePath);

    STARTUPINFO si;
    PROCESS_INFORMATION pi;

    ZeroMemory( &si, sizeof(si) );
    si.cb = sizeof(si);
   
    // this group of flags is for redirect (output) streams of external
    // program to file for additional logging
    si.dwFlags |= STARTF_USESTDHANDLES; 
    si.hStdInput = NULL;
    si.hStdError = h;
    si.hStdOutput = h;
    
    ZeroMemory( &pi, sizeof(pi) );

    // Start the child process.
    if( !CreateProcess( NULL, // No module name (use command line)
        formatted_string, // Command line
        NULL,           // Process handle not inheritable
        NULL,           // Thread handle not inheritable
        TRUE,//FALSE,          // Set handle inheritance to FALSE
        CREATE_NO_WINDOW,//0,              // No creation flags
        NULL,           // Use parent's environment block
        NULL,           // Use parent's starting directory
        &si,            // Pointer to STARTUPINFO structure
        &pi )           // Pointer to PROCESS_INFORMATION structure
    )
    {
        printf( "CreateProcess failed (%d).\n", GetLastError() );
        GetLastErrorAsString();
        return False;
    }

    // Wait until child process exits.
    WaitForSingleObject( pi.hProcess, INFINITE );

    // Close process and thread handles.
    CloseHandle( pi.hProcess );
    CloseHandle( pi.hThread );

    free(formatted_string);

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
    char const * lastSlash = strrchr(unique_part_of_fname, '\\');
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

char * get_fifo_fpath(char const * unique_part_of_fname, char ** outp)
{
    return get_unique_fpath("\\\\.\\pipe\\", unique_part_of_fname, "_singleinst.fifo", False, outp);
}

char * get_pid_fpath(char const * dir__, char const * unique_part_of_fname, char ** outp)
{
    return get_unique_fpath(dir__, unique_part_of_fname, "_singleinst.pid", False, outp);
}


char * get_home_fpath(char const * filename__, char ** outp)
{
    TCHAR homePath[MAX_PATH];

    TCHAR * logPath = NULL;

    // retrieve Windows user's home path
    DWORD result = GetEnvironmentVariableA("USERPROFILE", homePath, MAX_PATH);

    if (result > 0 && result < MAX_PATH) {

        TCHAR const * logName = filename__;//"singleinst.log";

        //TCHAR logPath[result + strlen(logName) + 2];
        logPath = (TCHAR *) malloc(sizeof(TCHAR) * (result + strlen(logName) + 2));
        logPath[0] = '\0';
        
        strcat(logPath, homePath);
        strcat(logPath, "\\");
        strcat(logPath, logName);

    } else {
        fprintf(stderr, "Error retrieving home path.\n");
    }

    if(outp)
        *outp = logPath;

    return logPath;
}

char * get_log_fpath(char ** outp)
{
    // get main process (parent) log path
    return get_home_fpath("singleinst.log", outp);
}

char * get_ext_prog_log_fpath(char ** outp)
{
    // get external program process log path
    return get_home_fpath("singleinst_ext_prog.log", outp);
}

void log_to_file(TCHAR const * logFilePath__)
{
    // redirect standard streams to specified file

    freopen(logFilePath__, "w", stdout);

    freopen(logFilePath__, "w", stderr);

}


int main(int argc, char * argv[])
{

    if(argc < 3){

        TCHAR * logFilePath = get_log_fpath(NULL);

        // redirect standard program streams to file (in user's home dir)
        log_to_file(logFilePath);

        printf("\n***\n"SI_IPC_VER_"\n***\n\n");

        printf("Arguments: 1) external program path (shared between pipe's reader and writers" \
                " processes), 2) single argument to external program (unique per each" \
                " process) to write in IPC pipe (4ex., path to document/picture).\n\nPlease note: 'external" \
                " program path' argument have unique (different from other args) backslash ('\\') string parsing logic, supporting explicit space escaping in paths." \
                " This means that you may provide some (non uniques per processes) flags to" \
                " external program path string; for this you must include them together with program" \
                " path in one single string, such as:\n\n> \"\\some path\\to\\single instance IPC.exe\" \"\\\\some\\ path\\\\to\\\\external\\ program.exe   argument\\ 1\\ to\\ external\\ program   argument\\ 2\\ to\\ external\\ program\"   \"IPC argument for write to pipe\".\n\nHere are some examples:" \
                " \n\n1) *Reader* > \"C:\\some fold\\single_instance.exe\" \"C:\\\\Program\\ Files\\\\GIMP\\ 2\\\\bin\\\\gimp-2.10.exe --new-instance\" \"C:\\Users\\Public\\Pictures\\Sample Pictures\\Desert.jpg\"" \
                " \n   *Writer* > \"C:\\some fold\\single_instance.exe\" \"C:\\\\Program\\ Files\\\\GIMP\\ 2\\\\bin\\\\gimp-2.10.exe --new-instance\" \"C:\\Users\\Public\\Pictures\\Sample Pictures\\Koala.jpg\";" \
                "\n\n2) *Reader* > \"C:\\some fold\\single_instance.exe\" \"C:\\\\Program\\ Files\\\\Mozilla\\ Firefox\\\\firefox.exe -console\" \"C:\\Users\\Public\\Pictures\\Sample Pictures\\Jellyfish.jpg\"" \
                " \n   *Writer* > \"C:\\some fold\\single_instance.exe\" \"C:\\\\Program\\ Files\\\\Mozilla\\ Firefox\\\\firefox.exe -console\" \"C:\\Users\\Public\\Pictures\\Sample Pictures\\Lighthouse.jpg\".\n\nHave a good day!:)\n\n");

        TCHAR * extProgLogFilePath = NULL; 

        printf("P.S. main process log: '%s', external program execution log: '%s'.\n", logFilePath, get_ext_prog_log_fpath(&extProgLogFilePath));

        fflush(stdout);

        free(extProgLogFilePath);

        // show notepad.exe text editor with program info
        ShellExecute(NULL, NULL, logFilePath, NULL, NULL, SW_SHOWNORMAL);

        free(logFilePath);

        return 0;
    }

    char * extern_prog_name = argv[1];

    char * extern_prog_single_arg = argv[2];

    char * extern_prog_without_flags = trim_after_non_esc_spc(extern_prog_name, strlen(extern_prog_name), NULL);

    char * pipe_file = get_fifo_fpath(extern_prog_without_flags, NULL);

    TCHAR * lpTempPathBuffer = (TCHAR*) malloc (sizeof(TCHAR) * MAX_PATH);//[MAX_PATH];

    // get Win Temp dir for pid (lock) file full path..
    /*DWORD dwRetVal =*/ GetTempPath(MAX_PATH, lpTempPathBuffer);

    char * pid_file = get_pid_fpath(lpTempPathBuffer, extern_prog_without_flags, NULL);

    free(extern_prog_without_flags);

    free(lpTempPathBuffer);


    HANDLE handle = CreateFileA(/*pid_file_full_path*/pid_file, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL , NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "Create pid (lock) file '%s' failed with error %d.\n", pid_file, GetLastError()); //pid_file_full_path);
        GetLastErrorAsString();
        return 1;
    }

    
    // Let's lock the pid file for IPC process start..

    //const DWORD allBitsSet = ~DWORD(0);
    DWORD flags = LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY; // LOCK_SH = 0, LOCK_EX = LOCKFILE_EXCLUSIVE_LOCK, LOCK_NB  = LOCKFILE_FAIL_IMMEDIATELY

    struct _OVERLAPPED overlapped1 = {0}, overlapped2 = {0};

    if (!LockFileEx(handle, flags, 0, MAXDWORD, MAXDWORD, &overlapped1)) {

        // second and other ("writer"/"client")

        printf("\n[I'm IPC's writer]\n");

        printf("\nWRITER-SPECIFIC PROGRAM START\n");

        fflush(stdout);

        HANDLE pipe;
        
        timespec timer = get_cur_time();

        for(;;){

            pipe = CreateFile(
                     pipe_file,
                     GENERIC_READ | GENERIC_WRITE,
                     FILE_SHARE_READ | FILE_SHARE_WRITE,
                     NULL,
                     OPEN_ALWAYS,
                     0,
                     NULL);

             if (pipe == INVALID_HANDLE_VALUE)
             {
                 /*printf("Pipe Error: %d.\n", GetLastError());
                 fflush(stdout);
                 GetLastErrorAsString();*/
             }
             else
             {
                printf("Pipe file ready!\n");
                fflush(stdout);
                break;
             }

             sleep_nano_ms(1);

             if(time_passed(timer) > READER_WAIT_SEC_)
             {
                printf("writer time passed..\n");
                fflush(stdout);
                exit(1);
             }
        }

        printf("Named pipe (fifo) successfully created.\n");


        char * message = extern_prog_single_arg;

        printf("Bytes number for write (exclude NULL-terminator): %d;\n", strlen(message));  
    
        printf("Message text: %s;\n", message);

        DWORD numWritten;

        WriteFile(pipe, message, strlen(message) + 1, &numWritten, NULL);

        printf("Bytes written to pipe: %d;\n", numWritten);

        CloseHandle(pipe);
        
        printf("WRITER-SPECIFIC PROGRAM END..\n");
        fflush(stdout);
         
    } 
    else
    {

        // first ("reader"/"server")

        TCHAR * logFilePath = get_log_fpath(NULL);

        // redirect stdout + stderr to file for parent process (IPC's 'reader')
        log_to_file(logFilePath);

        //printf("Log file path: '%s';\n", logFilePath);

        free(logFilePath);

        printf("IPC pipe (fifo) file path: '%s';\n", pipe_file);

        printf("Pid (lock) file path: '%s';\n", pid_file);


        printf("\n[I'm IPC's reader]\n");

        printf("\nREADER-SPECIFIC PROGRAM START\n");
        
        fflush(stdout);

        HANDLE pipe;

        char data[MAX_BUF_];
        DWORD numRead;
 

        strings_vector * svect = sv_init(&svect);

        // add external program name to vector (with whitespace escape)
        split_with_backslash(extern_prog_name, strlen(extern_prog_name), &svect);

        strings_vector * args_vect = sv_init(&args_vect);

        // add first single (only one) argument from reader
        sv_push_back(args_vect, extern_prog_single_arg);

        pipe = CreateNamedPipe(
                 pipe_file,
                 PIPE_ACCESS_INBOUND | PIPE_ACCESS_OUTBOUND,
                 PIPE_NOWAIT,
                 /*1*/PIPE_UNLIMITED_INSTANCES,
                 MAX_BUF_,
                 MAX_BUF_,
                 /*10*/120 * 1000,
                 NULL);

         if (pipe == INVALID_HANDLE_VALUE)
         {
            printf("Error create pipe(fifo) : %d", GetLastError());
            GetLastErrorAsString();
         }

        printf("Let's wait for writers. Timer: %.2f seconds.\n", READER_WAIT_SEC_);

        timespec t1 = get_cur_time();

        Bool exit_for = False;

        // NAMED PIPE SERVER'S READ WRITERS CYCLE 
        for(;;){

            ConnectNamedPipe(pipe, NULL);

            for(;;){

                ReadFile(pipe, data, MAX_BUF_, &numRead, NULL);

                if(numRead > 0){
                
                    char * new_message = data;
                    printf("Received new pipe message: '%s' (%d bytes amount);\n", new_message, strlen(new_message));
                    
                    // add other single arg/s from writer/s
                    sv_push_back(args_vect, new_message);
                    
                    DisconnectNamedPipe(pipe);
                    
                    break;
                }

                sleep_nano_ms(1);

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

        CloseHandle(pipe);

        if(!UnlockFileEx(handle, 0, MAXDWORD, MAXDWORD, &overlapped2)) {
          fprintf(stderr, "UnlockFileEx failed with error %d\n", GetLastError());
          GetLastErrorAsString();
          return 1;
        }

        // Let's ascii sort pipe inputs.;)
        sv_sort(args_vect, True);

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



