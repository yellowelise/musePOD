/* Linux adapter for the same catalog, installer and local inventory as the POD.
 * The renderer runs in its own state directory, outside the web root. */
#include <openssl/sha.h>
#include <spawn.h>
#include <sys/wait.h>
#include <errno.h>
extern char **environ;
static bool checksum(const void *p,size_t n,const uint8_t expected[32])
{
    unsigned char digest[SHA256_DIGEST_LENGTH];
    return SHA256(p,n,digest) && !memcmp(digest,expected,32);
}

static size_t download(const char *url,void *target,size_t capacity)
{
    /* Only the server process can set a test fixture directory. */
    const char *fixture=getenv("MUSEPOD_STORE_FIXTURE");
    if(fixture){
        char file[4096];
        if(snprintf(file,sizeof file,"%s/%s",fixture,url+strlen(SHOP_URL))>=(int)sizeof file)return 0;
        FILE *f=fopen(file,"rb");
        if(!f)return 0;
        size_t n=fread(target,1,capacity,f);
        bool ok=fgetc(f)==EOF && !ferror(f);
        fclose(f);
        return ok?n:0;
    }
    /* Use the system HTTPS client with a fixed origin, no shell or redirects. */
    char limit[24];
    snprintf(limit,sizeof limit,"%zu",capacity);
    char *args[]={"curl","-q","--silent","--fail","--proto","=https","--max-time","14",
                  "--max-filesize",limit,(char *)url,NULL};
    int pipefd[2];
    if(pipe(pipefd))return 0;
    posix_spawn_file_actions_t files;
    pid_t pid;
    int rc=posix_spawn_file_actions_init(&files);
    if(!rc){
        rc=posix_spawn_file_actions_adddup2(&files,pipefd[1],STDOUT_FILENO);
        if(!rc)rc=posix_spawn_file_actions_addclose(&files,pipefd[0]);
        if(!rc)rc=posix_spawn_file_actions_addclose(&files,pipefd[1]);
        if(!rc)rc=posix_spawn(&pid,"/usr/bin/curl",&files,NULL,args,environ);
        posix_spawn_file_actions_destroy(&files);
    }
    close(pipefd[1]);
    if(rc){close(pipefd[0]);return 0;}
    size_t n=0;
    int status=0;
    char extra;
    for(;;){
        ssize_t got=read(pipefd[0],n==capacity?(void *)&extra:(uint8_t *)target+n,n==capacity?1:capacity-n);
        if(got<0 && errno==EINTR)continue;
        if(!got)break;
        if(got<0 || n==capacity){n=0;break;}
        n+=got;
    }
    close(pipefd[0]);
    while(waitpid(pid,&status,0)<0)if(errno!=EINTR)return 0;
    return WIFEXITED(status) && WEXITSTATUS(status)==0?n:0;
}

static bool muse_avatar_files_mount(void)
{
    return !mkdir(STORE_FOLDER,0700) || errno==EEXIST;
}
static int esp_littlefs_info(const char *partition,size_t *total,size_t *used)
{
    (void)partition;
    DIR *d=opendir(STORE_FOLDER);
    if(!d)return -1;
    *total=4*1024*1024;
    *used=0;
    struct dirent *entry;
    while((entry=readdir(d))){
        size_t n=strlen(entry->d_name);
        struct stat st;
        if(n>4 && !strcmp(entry->d_name+n-4,".pod") &&
           !fstatat(dirfd(d),entry->d_name,&st,0) && S_ISREG(st.st_mode))
            *used+=((size_t)st.st_size+4095)/4096*4096;
    }
    closedir(d);
    return 0;
}
static bool muse_avatar_files_space(size_t needed)
{
    size_t total,used;
    return !esp_littlefs_info("files",&total,&used) && used<=total && needed<=total-used;
}
