#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "myfs.h"
#include <stdint.h>

int main(int argc, char** argv){ 

    if (strcmp(argv[1], "-help") == 0) {
        printf("\nUsage: ./EE442_2375434_PA2 <disk_image> <operation> [args]\n");
        printf("Operations:\n");
        printf("  -format                                   : Format the disk image\n");
        printf("  -write <source_file> <destination_file>   : Write a file into the disk image\n");
        printf("  -read <source_file> <destination_file>    : Read a file from the disk image\n");
        printf("  -delete <file>                            : Delete a file from the disk image\n");
        printf("  -list                                     : List all files in the disk image\n");
        printf("  -sorta                                    : Sort files alphabetically in the disk image\n");
        printf("  -rename <source_file> <new_name>          : Rename a file in the disk image\n");
        printf("  -duplicate <source_file>                  : Duplicate a file in the disk image\n");
        printf("  -search <file>                            : Search for a file in the disk image\n");
        printf("  -hide <file>                              : Hide a file in the disk image\n");
        printf("  -unhide <file>                            : Unhide a file in the disk image\n");
        printf("  -printfilelist                            : Print file list into filelist.txt\n");
        printf("  -printfat                                 : Print FAT table into fat.txt\n");
        printf("  -defragment                               : Defragment the disk image\n");
        printf("  -help                                     : Show this help message\n");
        return 0;
    }


    // Some checks for the command line arguments
    if( argv[1] == NULL) {
        printf("\nPlease specify the FILE ! ( Usage: ./EE442_2375434_PA2 <file> <operation>)\n");
        return 1;
    }

    if( argv[2] == NULL) {
        printf("\nPlease specify the OPERATION ! ( Usage: ./EE442_2375434_PA2 %s <operation>)\n", argv[1]);
        return 1;
    }


    // I will check if file can be opened or not.
    // If not, I will create a new one with dd command. Also, it will be formatted.
    // IMPORTANT : You should first run FORMAT command anything else, if you specify your own disk image.
    InitFS(argv[1]);


    //  3.1 - FORMAT 
    if (strcmp(argv[2], "-format") == 0) {
        Format();
        printf("Disk image formatted ! \n");
        return 0;
    }


    //  3.2 - Write 
    if (strcmp(argv[2], "-write") == 0) {
        if(argv[3] == NULL){
            printf("Please specify source_file for write ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -write <source_file> <destination_file> \n");
            return 1;
        }

        if(argv[4] == NULL){
            printf("Please specify destination_file for write ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -write <source_file> <destination_file> \n");
            return 1;
        }
        
        FILE* f = fopen(argv[3], "rb+");
        if (f == NULL) {
            printf("File not found ! \n");
            return 1;
        }

        Write(argv[3], argv[4]);
        printf("File is copied to disk image ! \n");
        return 0;
    }


    //  3.3 - Read
    if (strcmp(argv[2], "-read") == 0) {
        if(argv[3] == NULL){
            printf("Please specify source_file for read ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -read <source_file> <destination_file> \n");
            return 1;
        }

        if(argv[4] == NULL){
            printf("Please specify destination_file for read ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -read <source_file> <destination_file> \n");
            return 1;
        }
        
        FILE* f = fopen(argv[3], "rb+");
        if (f == NULL) {
            printf("File not found in current directory, we will create ! \n");

        }

        Read(argv[4], argv[3]);
        printf("Content is copied to %s! \n", argv[4]);
        return 0;
    }


    //  3.4 - Delete
    if (strcmp(argv[2], "-delete") == 0) {
       if(argv[3] == NULL){
            printf("Please specify file for Delete ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -delete file \n");
            return 1;
        }

        Delete(argv[3]);
        printf("File <%s> is deleted ! \n", argv[3]);

        return 0;
    }


    //  3.5 - List
    if (strcmp(argv[2], "-list") == 0) {
        List();
        return 0;
    }


    //  3.6 - Sort
    if (strcmp(argv[2], "-sorta") == 0) {
        Sort();
        return 0;
    }


    //  3.7 - Renaming
    if (strcmp(argv[2], "-rename") == 0) {
        if(argv[3] == NULL){
            printf("Please specify <source_file> for Renaming ! \n");
            printf("Usage ./EE442_2375434_PA2 disk –rename <source_file> <new_name> \n");
            return 1;
        }

        if(argv[4] == NULL){
            printf("Please specify <new_name> for Renaming ! \n");
            printf("Usage ./EE442_2375434_PA2 disk –rename <source_file> <new_name> \n");
            return 1;
        }
    
        Rename(argv[3], argv[4]);
        printf("File <%s> is renamed as <%s> ! \n", argv[3], argv[4]);

        return 0;
    }



    //  3.8 - Duplicating
    if (strcmp(argv[2], "-duplicate") == 0) {
        if(argv[3] == NULL){
            printf("Please specify <source_file> for duplicate ! \n");
            printf("Usage ./EE442_2375434_PA2 disk –duplicate <source_file> \n");
            return 1;
        }
    
        Duplicate(argv[3]);
        printf("File <%s> is duplicated with name <%s_copy> ! \n", argv[3],argv[3]);

        return 0;
    }


    //  3.9 - Searching
    if (strcmp(argv[2], "-search") == 0) {
        if(argv[3] == NULL){
            printf("Please specify <source_file> for Search ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -search <source_file> \n");
            return 1;
        }
    
        Search(argv[3]);
        return 0;
    }


    //  3.10 - Hiding
    if (strcmp(argv[2], "-hide") == 0) {
        if(argv[3] == NULL){
            printf("Please specify <source_file> for hiding ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -hide <source_file> \n");
            return 1;
        }
    
        Hide(argv[3]);
        printf("File <%s> is hidden now ! \n", argv[3]);
        return 0;
    }


    //  3.11 - Unhiding
    if (strcmp(argv[2], "-unhide") == 0) {
        if(argv[3] == NULL){
            printf("Please specify <source_file> for Unhiding ! \n");
            printf("Usage ./EE442_2375434_PA2 disk -unhide <source_file> \n");
            return 1;
        }
    
        Unhide(argv[3]);
        printf("File <%s> is unhidden now ! \n", argv[3]);
        return 0;
    }

    //  3.12 - Printing File List
    if (strcmp(argv[2], "-printfilelist") == 0) {
        PrintFileList();
        printf("File List content is written into filelist.txt\n");
        return 0;
    }

    //  3.13 - Printing FAT
    if (strcmp(argv[2], "-printfat") == 0) {
        PrintFAT();
        printf("FAT content is written into fat.txt\n");
        return 0;
    }

    
    //  3.14 - Disk Defragmentation
    if (strcmp(argv[2], "-defragment") == 0) {
        Defragment();
        printf("Defragmentation is done !\n");
        return 0;
    }


    
    printf("You didn't specify a proper operation !\n");
    printf("-help -format, -write, -read, -delete, -list, -sorta, -rename, -duplicate, -search, -hide, -unhide, -printfilelist, -printfat, -defragment\n");
    
    return 0;

}