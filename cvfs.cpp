
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h> //universal standard


#define MaxINODE 5 //50 //No of  inodes for linked list
#define MAXFD 50 // size of the user file descriptor table
#define MAXNAME 50 // longest file name, including the terminating '\0'

#define READ 1
#define WRITE 2

#define MAXFILESIZE 100 //2048

#define REGULAR 1 //type of file it supports ie.REGULAR eg. .txt,.cpp etc
#define SPECIAL 2 // ie. directory,device driver

#define START 0
#define CURRENT 1
#define END 2

typedef struct superblock
{
    int TotalInodes;
    int freeInodes;
}SUPERBLOCK,*PSUPERBLOCK;

typedef struct inode
{
    char FileName[MAXNAME];
    int InodeNumber;
    int FileSize;
    int FileActualSize;
    int FileType;
    char *Buffer; //To write data Maxfilesize
    int LinkCount;
    int ReferenceCount;
    int permission; //1 2 3
    struct inode *next; //next block i.e to next same inode structure (DILB)
}INODE,*PINODE,**PPINODE;

typedef struct filetable
{
    int readoffset;
    int writeoffset;
    int count;
    int mode; // 1 2 3
    PINODE ptrinode;
}FILETABLE,*PFILETABLE;

typedef struct ufdt
{
    PFILETABLE ptrfiletable;
}UFDT;

UFDT UFDTArr[MAXFD];
SUPERBLOCK SUPERBLOCKobj; // global variable;
PINODE head = NULL; // shikshakachya dokyatli value

void man(char *name)
{
    if(name == NULL) return;

    if(strcmp(name,"create") == 0)
    {
        printf("Description : Used to create new regular file\n");
        printf("Usage : create File_name Permission(1 = read, 2 = write, 3 = read+write)\n");
    }
    else if(strcmp(name,"read") == 0)
    {
        printf("Description : Used to read the data from the regular file\n");
        printf("Usage : read File_name No_Of_bytes_To_Read\n");
    }
    else if(strcmp(name,"write") == 0)
    {
        printf("Description : Used to write in the file\n");
        printf("Usage : write File_name\nAfter this enter the data that we want to write\n");
    }
    else if((strcmp(name,"ls") == 0) || (strcmp(name,"Is") == 0))
    {
        printf("Description : Used to list all the information of files\n");
        printf("Usage : ls\n");
    }
    else if(strcmp(name,"stat") == 0)
    {
        printf("Description : Used to Display the information of file\n");
        printf("Usage : stat File_name\n");
    }
    else if(strcmp(name,"fstat") == 0)
    {
        printf("Description : Used to display information of file\n");
        printf("Usage : fstat File_Descriptor\n");
    }
    else if(strcmp(name,"truncate") == 0)
    {
        printf("Description : Used to remove the data from the file\n");
        printf("Usage : truncate File_name\n");
    }
    else if(strcmp(name,"open") == 0)
    {
        printf("Description : Used to open the existing file\n");
        printf("Usage : open File_name mode(1 = read, 2 = write, 3 = read+write)\n");
    }
    else if(strcmp(name,"close") == 0)
    {
        printf("Description : Used to close opened file\n");
        printf("Usage : close File_name\n");
    }
    else if(strcmp(name,"closeall") == 0)
    {
        printf("Description : Used to close all opened file\n");
        printf("Usage : closeall\n");
    }
    else if((strcmp(name,"lseek") == 0) || (strcmp(name,"Iseek") == 0))
    {
        printf("Description : Used to change file offset\n");
        printf("Usage : lseek File_Name ChangeInOffset StartPoint(0 = start, 1 = current, 2 = end)\n");
    }
    else if(strcmp(name,"rm") == 0)
    {
        printf("Description : Used to delete the file\n");
        printf("Usage : rm File_Name\n");
    }
    else
    {
        printf("ERROR : No manual entry available.\n");
    }
}

void DisplayHelp()
{
    printf("ls : To List out the all files\n");
    printf("clear : To clear console\n");
    printf("create : To create a new file\n");
    printf("open : To open the files\n");
    printf("close : To close the file\n");
    printf("closeall : To close all opened files\n");
    printf("read : To read the content from the file\n");
    printf("write : To write content into files\n");
    printf("lseek : To change the read or write offset\n");
    printf("stat : To Display information of file using the name\n");
    printf("fstat : To Display information of file using file descriptor\n");
    printf("truncate : To remove all data from file\n");
    printf("rm : To Delete the file\n");
    printf("man : To display the manual of a command\n");
    printf("exit : To Terminate file system\n");
}

// Returns the first open descriptor whose inode has this name, or -1
int GetFDFromName(char *name)
{
    int i = 0;

    if(name == NULL)
    {
        return -1;
    }

    while(i < MAXFD)
    {
        if((UFDTArr[i].ptrfiletable != NULL) && (strcmp(UFDTArr[i].ptrfiletable->ptrinode->FileName,name) == 0))
        {
            return i;
        }
        i++;
    }
    return -1;
}

// Returns the inode of an existing file, or NULL. Free inodes are skipped.
PINODE Get_Inode(char *name)
{
    PINODE temp = head;

    if(name == NULL)
            return NULL;
    while(temp!=NULL)
    {
        if((temp->FileType != 0) && (strcmp(name,temp->FileName) == 0))
            break;
        temp = temp->next;
    }
    return temp;
}

void CreateDILB()
{
    int i = 1;
    PINODE newn = NULL;
    PINODE temp = head;

    while(i<= MaxINODE) // it will create the total all inodes ie. 5
    {
        newn = (PINODE)calloc(1,sizeof(INODE)); // calloc: name, sizes and permission start at zero
        if(newn == NULL)
        {
            printf("ERROR : Unable to allocate the inode list\n");
            exit(EXIT_FAILURE);
        }

        newn->LinkCount = 0; //Initializaltion
        newn->ReferenceCount = 0; //initial
        newn->FileType = 0;
        newn->FileSize = 0;

        newn->Buffer = NULL;
        newn->next = NULL;

        newn->InodeNumber = i;

        if(temp == NULL)
        {
            head = newn;
            temp = head;
        }
        else
        {
            temp->next = newn;
            temp = temp->next;
        }
        i++;
    }
    printf("DILB created successfully\n");
}

void InitialSuperBlock()
{
    int i = 0;
    while(i < MAXFD)
    {
        UFDTArr[i].ptrfiletable = NULL;
        i++;
    }
    SUPERBLOCKobj.TotalInodes = MaxINODE;
    SUPERBLOCKobj.freeInodes = MaxINODE;
}

// Creates the file and opens it with mode = permission. Returns the descriptor.
int CreateFile(char *name,int permission)
{
    int i = 0;
    PINODE temp = head;

    if((name == NULL) || (permission < READ) || (permission > READ + WRITE) || (strlen(name) >= MAXNAME))
    {
        return -1;
    }
    if(SUPERBLOCKobj.freeInodes == 0)
    {
        return -2;
    }
    if(Get_Inode(name) != NULL)
    {
        return -3;
    }

    while(temp != NULL)
    {
        if(temp->FileType == 0)
        {
            break;
        }
        temp=temp->next;
    }
    if(temp == NULL)
    {
        return -2;
    }

    while(i < MAXFD)
    {
        if(UFDTArr[i].ptrfiletable == NULL)
        {
            break;
        }
        i++;
    }
    if(i == MAXFD)
    {
        return -5;
    }

    UFDTArr[i].ptrfiletable = (PFILETABLE)malloc(sizeof(FILETABLE));
    if(UFDTArr[i].ptrfiletable == NULL)
    {
        return -4;
    }
    temp->Buffer = (char *)calloc(MAXFILESIZE,1);
    if(temp->Buffer == NULL)
    {
        free(UFDTArr[i].ptrfiletable);
        UFDTArr[i].ptrfiletable = NULL;
        return -4;
    }
    (SUPERBLOCKobj.freeInodes)--;

    UFDTArr[i].ptrfiletable->count = 1;
    UFDTArr[i].ptrfiletable->mode = permission;
    UFDTArr[i].ptrfiletable->readoffset = 0;
    UFDTArr[i].ptrfiletable->writeoffset = 0;

    UFDTArr[i].ptrfiletable->ptrinode = temp;

    snprintf(temp->FileName,MAXNAME,"%s",name);
    temp->FileType = REGULAR;
    temp->ReferenceCount = 1;
    temp->LinkCount = 1;
    temp->FileSize = MAXFILESIZE;
    temp->FileActualSize = 0;
    temp->permission = permission;

    return i;
}

// rm_File("Demo.txt") : closes every descriptor of the file, then frees its inode
int rm_File(char * name)
{
    int i = 0;
    PINODE temp = Get_Inode(name);

    if(temp == NULL)
    {
        return -1;
    }

    for(i = 0; i < MAXFD; i++)
    {
        if((UFDTArr[i].ptrfiletable != NULL) && (UFDTArr[i].ptrfiletable->ptrinode == temp))
        {
            free(UFDTArr[i].ptrfiletable);
            UFDTArr[i].ptrfiletable = NULL;
        }
    }

    (temp->LinkCount)--;

    if(temp->LinkCount <= 0)
    {
        free(temp->Buffer);
        temp->Buffer = NULL;
        temp->FileName[0] = '\0';
        temp->FileType = 0;
        temp->FileSize = 0;
        temp->FileActualSize = 0;
        temp->LinkCount = 0;
        temp->ReferenceCount = 0;
        temp->permission = 0;
        (SUPERBLOCKobj.freeInodes)++;
    }
    return 0;
}

// Returns the number of bytes copied into arr (arr must hold isize bytes)
int ReadFile(int fd,char * arr,int isize)
{
    int read_size = 0;

    if((fd < 0) || (fd >= MAXFD) || (UFDTArr[fd].ptrfiletable == NULL) || (arr == NULL) || (isize <= 0))
    {
        return -1;
    }

    if(UFDTArr[fd].ptrfiletable->mode != READ && UFDTArr[fd].ptrfiletable->mode != READ+WRITE)
    {
        return -2;
    }

    if(UFDTArr[fd].ptrfiletable->ptrinode->permission != READ && UFDTArr[fd].ptrfiletable->ptrinode->permission != READ+WRITE)
    {
        return -2;
    }
    if(UFDTArr[fd].ptrfiletable->ptrinode->FileType != REGULAR)
    {
        return -4;
    }
    if(UFDTArr[fd].ptrfiletable->readoffset >= UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize)
    {
        return -3;
    }

    read_size = (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize)-(UFDTArr[fd].ptrfiletable->readoffset);
    if(read_size > isize)
    {
        read_size = isize;
    }

    memcpy(arr,(UFDTArr[fd].ptrfiletable->ptrinode->Buffer) + (UFDTArr[fd].ptrfiletable->readoffset),read_size);
    UFDTArr[fd].ptrfiletable->readoffset = UFDTArr[fd].ptrfiletable->readoffset + read_size;

    return read_size;
}

// Writes as much of arr as fits in the file. Returns the number of bytes written.
int WriteFile(int fd,char *arr,int isize)
{
    int space = 0;

    if((fd < 0) || (fd >= MAXFD) || (UFDTArr[fd].ptrfiletable == NULL) || (arr == NULL) || (isize <= 0))
    {
        return -4;
    }

    if(((UFDTArr[fd].ptrfiletable->mode) != WRITE) && ((UFDTArr[fd].ptrfiletable->mode)!= READ+WRITE))
    {
        return -1;
    }

    if((UFDTArr[fd].ptrfiletable->ptrinode->FileType) != REGULAR)
    {
        return -3;
    }

    space = MAXFILESIZE - (UFDTArr[fd].ptrfiletable->writeoffset);
    if(space <= 0)
    {
        return -2;
    }
    if(isize > space)
    {
        isize = space;
    }

    memcpy((UFDTArr[fd].ptrfiletable->ptrinode->Buffer) + (UFDTArr[fd].ptrfiletable->writeoffset),arr,isize);

    (UFDTArr[fd].ptrfiletable->writeoffset) = (UFDTArr[fd].ptrfiletable->writeoffset)+isize;

    if((UFDTArr[fd].ptrfiletable->writeoffset) > (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize))
    {
        (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize) = (UFDTArr[fd].ptrfiletable->writeoffset);
    }

    return isize;
}

int OpenFile(char *name,int mode)
{
    int i = 0;
    PINODE temp = NULL;

    if((name == NULL) || (mode < READ) || (mode > READ + WRITE))
    {
        return -1;
    }
    temp = Get_Inode(name);
    if(temp == NULL)
    {
        return -2;
    }
    if((temp->permission & mode) != mode) // e.g. a write-only file cannot be opened for reading
    {
        return -3;
    }

    while(i < MAXFD)
    {
        if(UFDTArr[i].ptrfiletable == NULL)
        {
            break;
        }
        i++;
    }
    if(i == MAXFD)
    {
        return -4;
    }

    UFDTArr[i].ptrfiletable = (PFILETABLE)malloc(sizeof(FILETABLE));
    if(UFDTArr[i].ptrfiletable == NULL)
    {
        return -5;
    }
    UFDTArr[i].ptrfiletable->count = 1;
    UFDTArr[i].ptrfiletable->mode = mode;
    UFDTArr[i].ptrfiletable->readoffset = 0;
    UFDTArr[i].ptrfiletable->writeoffset = 0;
    UFDTArr[i].ptrfiletable->ptrinode = temp;
    (UFDTArr[i].ptrfiletable->ptrinode->ReferenceCount)++;

    return i;
}

// Closes the first open descriptor of the file and frees its slot for reuse
int CloseFileByName(char *name)
{
    int i = 0;
    i = GetFDFromName(name);

    if(i == -1)
    {
        return -1;
    }

    if(UFDTArr[i].ptrfiletable->ptrinode->ReferenceCount > 0)
    {
        (UFDTArr[i].ptrfiletable->ptrinode->ReferenceCount)--;
    }
    free(UFDTArr[i].ptrfiletable);
    UFDTArr[i].ptrfiletable = NULL;

    return 0;
}

void CloseAllFile()
{
    int i = 0;
    while(i < MAXFD)
    {
        if(UFDTArr[i].ptrfiletable != NULL)
        {
            if(UFDTArr[i].ptrfiletable->ptrinode->ReferenceCount > 0)
            {
                (UFDTArr[i].ptrfiletable->ptrinode->ReferenceCount)--;
            }
            free(UFDTArr[i].ptrfiletable);
            UFDTArr[i].ptrfiletable = NULL;
        }
        i++;
    }
}

int LseekFile(int fd,int size,int from)
{
    int newoffset = 0;

    if((fd < 0) || (fd >= MAXFD) || (UFDTArr[fd].ptrfiletable == NULL) || (from < START) || (from > END))
    {
        return -1;
    }
    if((UFDTArr[fd].ptrfiletable->mode == READ) || (UFDTArr[fd].ptrfiletable->mode == READ + WRITE))
    {
        if(from == CURRENT)
        {
            newoffset = (UFDTArr[fd].ptrfiletable->readoffset) + size;
        }
        else if(from == START)
        {
            newoffset = size;
        }
        else // END
        {
            newoffset = (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize) + size;
        }

        if((newoffset < 0) || (newoffset > UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize))
        {
            return -1;
        }
        (UFDTArr[fd].ptrfiletable->readoffset) = newoffset;
    }
    else if(UFDTArr[fd].ptrfiletable->mode == WRITE)
    {
        if(from == CURRENT)
        {
            newoffset = (UFDTArr[fd].ptrfiletable->writeoffset) + size;
        }
        else if(from == START)
        {
            newoffset = size;
        }
        else // END
        {
            newoffset = (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize) + size;
        }

        if((newoffset < 0) || (newoffset > MAXFILESIZE))
        {
            return -1;
        }
        if(newoffset > (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize)) // seeking past the end grows the file; the gap reads as zero bytes
        {
            (UFDTArr[fd].ptrfiletable->ptrinode->FileActualSize) = newoffset;
        }
        (UFDTArr[fd].ptrfiletable->writeoffset) = newoffset;
    }
    return 0;
}

void Is_file()
{
    PINODE temp = head;

    if(SUPERBLOCKobj.freeInodes == MaxINODE)
    {
        printf("error : There are no files\n");
        return;
    }
    printf("\nFile Name\tInode numbers\tFile size\tLink count\n");
    printf("--------------------------------------------------------------\n");
    while(temp != NULL)
    {
        if(temp->FileType != 0)
        {
            printf("%s\t\t%d\t\t%d\t\t%d\n",temp->FileName,temp->InodeNumber,temp->FileActualSize,temp->LinkCount);
        }
        temp = temp -> next;
    }
    printf("--------------------------------------------------------------\n");
}

int fstat_file(int fd)
{
    PINODE temp = NULL;

    if((fd < 0) || (fd >= MAXFD))
    {
        return -1;
    }

    if(UFDTArr[fd].ptrfiletable == NULL)
    {
        return -2;
    }
    temp = UFDTArr[fd].ptrfiletable->ptrinode;

    printf("\n-------Statistical Information about file--------\n");
    printf("File name : %s\n",temp->FileName);
    printf("Inode Number %d\n",temp->InodeNumber);
    printf("File size : %d\n",temp->FileSize);
    printf("Actual File size : %d\n",temp->FileActualSize);
    printf("Link count : %d\n",temp->LinkCount);
    printf("Reference count : %d\n",temp->ReferenceCount);

    if(temp->permission == 1)
    {
        printf("File Permission : Read Only\n");
    }
    else if(temp->permission == 2)
    {
        printf("File Permission : Write\n");
    }
    else if(temp->permission == 3)
    {
        printf("File Permission : Read & Write\n");
    }
    printf("------------------------------------------------------\n\n");

    return 0;
}

int stat_file(char * name)
{
    PINODE temp = NULL;

    if(name == NULL)
    {
        return -1;
    }
    temp = Get_Inode(name);
    if(temp == NULL)
    {
        return -2;
    }

    printf("\n-----------Statistical Information about file-----------\n");
    printf("File name : %s\n",temp->FileName);
    printf("Inode Number %d\n",temp->InodeNumber);
    printf("File size : %d\n",temp->FileSize);
    printf("Actual File Size : %d\n",temp->FileActualSize);
    printf("Link count : %d\n",temp->LinkCount);
    printf("Reference count : %d\n",temp->ReferenceCount);

    if(temp->permission == 1)
    {
        printf("File permission : Read only\n");
    }
    else if(temp->permission == 2)
    {
        printf("File permission : Write \n");
    }
    else if(temp->permission == 3)
    {
        printf("File permission : Read + Write\n");
    }
    printf("---------------------------------------------------\n\n");

    return 0;
}

// Frees every descriptor, buffer and inode before the program exits
void DestroyFS()
{
    PINODE temp = head;
    PINODE next = NULL;

    CloseAllFile();
    while(temp != NULL)
    {
        next = temp->next;
        free(temp->Buffer);
        free(temp);
        temp = next;
    }
    head = NULL;
}

// Empties the file and rewinds every open descriptor of it
int truncate_File(char *name)
{
    int i = 0;
    PINODE temp = Get_Inode(name);

    if(temp == NULL)
    {
        return -1;
    }

    memset(temp->Buffer,0,MAXFILESIZE);
    temp->FileActualSize = 0;

    for(i = 0; i < MAXFD; i++)
    {
        if((UFDTArr[i].ptrfiletable != NULL) && (UFDTArr[i].ptrfiletable->ptrinode == temp))
        {
            UFDTArr[i].ptrfiletable->readoffset = 0;
            UFDTArr[i].ptrfiletable->writeoffset = 0;
        }
    }
    return 0;
}



int main()
{
    char *ptr = NULL;
    int ret = 0,fd = 0,count = 0,size = 0;
    char command[4][80],str[80],arr[1024];

    InitialSuperBlock();
    CreateDILB();

    while(1)
    {
        str[0] = '\0'; // to make str string free ie. mokli

        printf("\nMarvellous VFS : >");
        fflush(stdout);

        if(fgets(str,sizeof(str),stdin) == NULL) // end of input (Ctrl+D or a piped script) ends the session
        {
            printf("\n");
            break;
        }

        count = sscanf(str,"%79s %79s %79s %79s",command[0],command[1],command[2],command[3]);

        if(count <= 0) // empty line
        {
            continue;
        }
        else if(count == 1) // command madhale kiti words ahet 1 asa
        {
            if((strcmp(command[0],"ls") == 0) || (strcmp(command[0],"Is") == 0))
            {
                Is_file(); //traverse karun display kela
            }
            else if(strcmp(command[0],"closeall") == 0)
            {
                CloseAllFile();
                printf("All files closed successfully\n");
                continue;
            }
            else if(strcmp(command[0],"clear") == 0)
            {
                printf("\033[2J\033[H"); // ANSI clear screen, works in any Linux terminal
                continue;
            }
            else if(strcmp(command[0],"help") == 0)
            {
                DisplayHelp();
                continue;
            }
            else if(strcmp(command[0],"exit") == 0)
            {
               printf("Terminating the Marvellous Virtual file system\n");
               break;
            }
            else
            {
                printf("\nERROR : Command not found!!!\n");
                continue;
            }

        }
        else if(count == 2)
        {
            if(strcmp(command[0],"stat") == 0)
            {
                ret = stat_file(command[1]);
                if(ret == -1)
                {
                    printf("Error : Incorrect parameter\n");
                }
                if(ret == -2)
                {
                    printf("ERROR : There is no such file\n");
                }
                continue;
            }
            else if(strcmp(command[0],"close") == 0)
            {
                ret = CloseFileByName(command[1]);
                if(ret == -1)
                {
                    printf("Error : there is no such open file\n");
                }
                else
                {
                    printf("File closed successfully\n");
                }
                continue;
            }
            else if(strcmp(command[0],"fstat") == 0)
            {
                ret = fstat_file(atoi(command[1]));
                if(ret == -1)
                {
                    printf("Error : Incorrect parameters\n");
                }
                if(ret == -2)
                {
                    printf("Error : There is no such files\n");
                }
                continue;
            }
            else if(strcmp(command[0],"rm") == 0)
            {
                ret = rm_File(command[1]);
                if(ret == -1)
                {
                    printf("Error : There is no such file\n");
                }
                else
                {
                    printf("File deleted successfully\n");
                }
                continue;
            }
            else if(strcmp(command[0],"man") == 0)
            {
                man(command[1]);
            }
            else if(strcmp(command[0],"write") == 0)
            {
                fd = GetFDFromName(command[1]);
                if(fd == -1)
                {
                    printf("Error : incorrect parameter (is the file open?)\n");
                    continue;
                }
                printf("Enter the data : \n");
                fflush(stdout);
                if(fgets(arr,sizeof(arr),stdin) == NULL)
                {
                    printf("Error : Incorrect parameter\n");
                    continue;
                }
                arr[strcspn(arr,"\n")] = '\0';

                size = strlen(arr);
                if(size == 0)
                {
                    printf("Error : Incorrect parameter\n");
                    continue;
                }
                ret = WriteFile(fd,arr,size);
                if(ret == -1)
                {
                    printf("Error : permission denied\n");
                }
                if(ret == -2)
                {
                    printf("Error : There is no sufficient memory to write\n");
                }
                if(ret == -3)
                {
                    printf("Error : It is not the regular file\n");
                }
                if(ret == -4)
                {
                    printf("Error : Incorrect parameter\n");
                }
                if(ret > 0)
                {
                    printf("%d byte(s) written\n",ret);
                    if(ret < size)
                    {
                        printf("Warning : file is full, %d byte(s) were not written\n",size - ret);
                    }
                }
            }
            else if(strcmp(command[0],"truncate") == 0)
            {
                ret = truncate_File(command[1]);
                if(ret == -1)
                {
                    printf("Error : Incorrect parameter\n");
                }
                else
                {
                    printf("File truncated successfully\n");
                }
            }
            else
            {
                printf("\nError : command not found !!!\n");
                continue;
            }
        }
        else if(count == 3)
        {
            if(strcmp(command[0],"create") == 0)
            {
                ret = CreateFile(command[1],atoi(command[2]));
                if(ret >= 0)
                {
                    printf("File is successfully created with the descriptor : %d\n",ret);
                }
                if(ret == -1)
                {
                    printf("Error : incorrect parameter\n");
                }
                if(ret == -2)
                {
                    printf("Error : There is no inodes\n");
                }
                if(ret == -3)
                {
                    printf("Error : File already exists\n");
                }
                if(ret == -4)
                {
                    printf("Error : Memory allocation failure\n");
                }
                if(ret == -5)
                {
                    printf("Error : Too many open files\n");
                }
                continue;
            }
            else if(strcmp(command[0],"open") == 0)
            {
                ret = OpenFile(command[1],atoi(command[2]));
                if(ret >= 0)
                {
                    printf("File is successfully opened with the file descriptor : %d\n",ret);
                }
                if(ret == -1)
                {
                    printf("Error : Incorrect parameter\n");
                }
                if(ret == -2)
                {
                    printf("Error : file not present\n");
                }
                if(ret == -3)
                {
                    printf("Error : Permission denied\n");
                }
                if(ret == -4)
                {
                    printf("Error : Too many open files\n");
                }
                if(ret == -5)
                {
                    printf("Error : Memory allocation failure\n");
                }
                continue;
            }
            else if(strcmp(command[0],"read") == 0)
            {
                fd = GetFDFromName(command[1]);
                if(fd == -1)
                {
                    printf("Error : Incorrect parameter (is the file open?)\n");
                    continue;
                }
                size = atoi(command[2]);
                if((size <= 0) || (size > MAXFILESIZE))
                {
                    printf("Error : Incorrect parameter\n");
                    continue;
                }
                ptr = (char *)malloc(size + 1);
                if(ptr == NULL)
                {
                    printf("Error : Memory allocation failure\n");
                    continue;
                }
                ret = ReadFile(fd,ptr,size);
                if(ret == -1)
                {
                    printf("Error : File not existing\n");
                }
                if(ret == -2)
                {
                    printf("Error : permission denied\n");
                }
                if(ret == -3)
                {
                    printf("Error : Reached at the end of the file\n");
                }
                if(ret == -4)
                {
                    printf("Error : It is not regular file\n");
                }
                if(ret == 0)
                {
                    printf("Error : File Empty\n");
                }
                if(ret > 0)
                {
                    fwrite(ptr,1,ret,stdout);
                    printf("\n");
                }
                free(ptr);
                ptr = NULL;
                continue;
            }
            else
            {
                printf("Error : Command not found !!!\n");
                continue;
            }

        }
        else if(count == 4)
        {
            if((strcmp(command[0],"lseek") == 0) || (strcmp(command[0],"Iseek") == 0))
            {
                fd = GetFDFromName(command[1]);
                if(fd == -1)
                {
                    printf("Error : Incorrect parameter\n");
                    continue;
                }
                ret = LseekFile(fd,atoi(command[2]),atoi(command[3]));
                if(ret == -1)
                {
                    printf("Error : Unable to perform lseek\n");
                }
                else
                {
                    printf("Offset changed successfully\n");
                }
            }
            else
            {
                printf("Error : Command not found !!!\n");
                continue;
            }
        }
        else
        {
            printf("\nError : Command not found !!!\n");
            continue;
        }

    }

    DestroyFS();
    return 0;
}
