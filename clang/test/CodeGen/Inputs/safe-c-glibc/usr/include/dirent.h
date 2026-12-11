typedef struct __dirstream DIR;
struct dirent { unsigned long d_ino; char d_name[256]; };
DIR *opendir(const char *);
struct dirent *readdir(DIR *);
int closedir(DIR *);
