#include <stdio.h>
#include <stdlib.h> 
#include <string.h>
#include <stdint.h>
#include "myfs.h"

#define FAT_SIZE 4096 * 4           // in terms of Bytes
#define LIST_SIZE 128 * 256         // in terms of Bytes
#define DATA_SIZE 4096 * 512        // in terms of Bytes
#define DATA_BLOCK_SIZE 512        // in terms of Bytes

FILE *disk = NULL;

// Try to open the disk image file. If it does not exist, create a new one. 
// Also, gives some information about the process to user.
void InitFS(char* file_name) {
    disk = fopen(file_name, "rb+"); 

    if (disk == NULL) {
        char command[256];
        snprintf(command, sizeof(command), "dd if=/dev/zero of=%s bs=2146304 count=1", file_name);
        int ret = system(command);
        
        
        if (ret != 0) {
            fprintf(stderr,"Error: Failed to execute dd command\n");
            exit(EXIT_FAILURE);
        }

        disk = fopen(file_name, "rb+");

        Format();
        
        printf("Scanned but not found! Disk file '%s' created and opened by dd command !\n", file_name);
    }
}


// Format the disk image file.
// It will format the FAT and FL portion of the disk image.
// Data portion will be left as it is. 
// So, metadata is changed, data is there.
void Format() {
    fseek(disk, 0, SEEK_SET);
    unsigned char fat_zeros[FAT_SIZE] = {0};
    fat_zeros[0] = 0xFF;
    fat_zeros[1] = 0xFF;
    fat_zeros[2] = 0xFF;
    fat_zeros[3] = 0xFF;
    fwrite(fat_zeros, 1, sizeof(fat_zeros), disk);

    unsigned char list_zeros[LIST_SIZE] = {0};
    fseek(disk, FAT_SIZE, SEEK_SET);
    fwrite(list_zeros, 1, sizeof(list_zeros), disk);

    unsigned char data_zeros[DATA_SIZE] = {0};
    fseek(disk, FAT_SIZE + LIST_SIZE, SEEK_SET);
    fwrite(data_zeros, 1, sizeof(data_zeros), disk);
}


// Write the content of a file to the disk image.
// Write to FL first.
// Then, block by block write to FAT and DATA. => Iteratively !
void Write(char *srcPath, char *destFileName) {
    FILE *srcFile = fopen(srcPath, "rb");
    
    if (srcFile == NULL) {
        fprintf(stderr,"ERROR : cannot open source file");    
        exit(EXIT_FAILURE);
    }

    fseek(srcFile, 0, SEEK_END);
    long fileSize = ftell(srcFile);

    unsigned char *buffer = malloc(fileSize);

    if (buffer == NULL) {
        fprintf(stderr,"ERROR : cannot allocate memory !");
        fclose(srcFile);
        exit(EXIT_FAILURE);
    }

    fseek(srcFile, 0, SEEK_SET);

    fread(buffer, 1, fileSize, srcFile);
    fclose(srcFile);

    // at this point we know fileSize and data of the source file ! check file size and available place !
    int num_of_available_block = CountAvailableSlots();

    if (num_of_available_block * 512 < fileSize) {
        fprintf(stderr,"ERROR : not enough space in disk !");
        free(buffer);
        exit(EXIT_FAILURE);
    }

    int first_av_slot_FAT = FindFirstAvailableFATSlot(1);
    if (first_av_slot_FAT == -1) {
        fprintf(stderr,"ERROR : cannot put anymore file to disk (due to FAT) !");
        free(buffer);
        exit(EXIT_FAILURE);
    }

    int first_av_slot_FL = FindFirstAvailableFLSlot();
    if (first_av_slot_FL == -1) {
        fprintf(stderr,"ERROR : cannot put anymore file to disk (due to FL) !");
        free(buffer);
        exit(EXIT_FAILURE);
    }

    // write to FL first!
    WriteToFL(first_av_slot_FL, destFileName, first_av_slot_FAT, fileSize);

    // write to FAT next  => Iteratively !
    // Calculate the number of blocks needed for the file.
    int req_full_block = (fileSize - 1) / DATA_BLOCK_SIZE;
    int remaining_full_block = (fileSize - 1) / 512;
    
    while(1) {
        if(remaining_full_block == 0) {
            
            WriteToFAT(first_av_slot_FAT, 0xFFFFFFFF);
            size_t last_block_size = (fileSize == 0) ? 0 : ((fileSize - 1) % DATA_BLOCK_SIZE) + 1;
            WriteToData(first_av_slot_FAT, &buffer[req_full_block * DATA_BLOCK_SIZE], last_block_size);
            break;
        }else {
            int next_av_slot_FAT = FindFirstAvailableFATSlot(first_av_slot_FAT + 1);
            if (next_av_slot_FAT == -1) {
                fprintf(stderr,"ERROR: no more FAT slots!");
                free(buffer);
                exit(EXIT_FAILURE);
            }

            WriteToFAT(first_av_slot_FAT, next_av_slot_FAT);
            WriteToData(first_av_slot_FAT, &buffer[(req_full_block - remaining_full_block) * DATA_BLOCK_SIZE],DATA_BLOCK_SIZE);

            first_av_slot_FAT = next_av_slot_FAT;
            remaining_full_block--;
        }
    }   

    fflush(disk);
}


// Delete a file from the disk image.
// Try to find the file in the FL, delete it from the FL.
// Delete from FAT, not from DATA.
// It also doesnt touch the data portion of the disk image.
// It just marks the blocks as free in the FAT.
void Delete(char *filename) {
    int fl_slot = FindTheFLSlot(filename);
    if (fl_slot == -1) {
        fprintf(stderr,"ERROR : file not found (in FL) !");
        exit(EXIT_FAILURE);
    }
    int fat_start = DeleteFromFL(fl_slot);

    DeleteFromFAT(fat_start);
}


// Read the content of a file from the disk image.
// WriteToComputer function will write the data to the destination path.
// That function will calculate needed block reads and accordingly read from the DATA and write to the destination path.
void Read(char *srcFileName, char *destPath) {
    int fl_slot = FindTheFLSlot(destPath);
    if (fl_slot == -1) {
        fprintf(stderr,"ERROR : file not found (in FL) !");
        exit(EXIT_FAILURE);
    }

    int file_size = ReadSizeOfTheFile(fl_slot);
    int first_block = ReadStartBlockOfTheFile(fl_slot);

    int res = WriteToComputer(srcFileName, file_size, first_block);
    if (res == -1) {
        fprintf(stderr,"ERROR : writing to dest path is unsuccessful !");
        exit(EXIT_FAILURE);
    }
}


// List the files in the disk image.
// File names with '.' at the beginning are hidden files. => They are not shown in the list.
// Not sorted by size.
void List() {
    fseek(disk, FAT_SIZE, SEEK_SET);    // go to begining of file list

    PrintListHeader("\nLIST Result :");
    
    for (int i = 0; i < 128; i++) {
        unsigned char fileName_mem[248];
        unsigned char fileSize_mem[4];

        fread(fileName_mem, 1, 248, disk);

        char fileName_value[248] = {0};
        memcpy(fileName_value, fileName_mem, 248);

        fseek(disk, FAT_SIZE + 256 * i + 248 + 4, SEEK_SET);        // go to last 4 bytes        
        fread(fileSize_mem, 1, 4, disk);

        unsigned int fileSize_value = (fileSize_mem[0]) | (fileSize_mem[1] << 8) | (fileSize_mem[2] << 16) | (fileSize_mem[3] << 24);
        
        if (fileSize_mem[0] == '\0') {
            continue;
        }

        if(fileName_mem[0] == '.') {
            continue;
        }
        
        PrintFileNameAndSize(fileName_value, fileSize_value);
    }
}


// Sort the files in the disk image by size.
// File names with '.' at the beginning are hidden files. => They are not shown in the list.
void Sort() {
    FileListEntry ListEntries[128];

    fseek(disk, FAT_SIZE, SEEK_SET);    // go to begining of file list

    PrintListHeader("\nSORT Result :");

    int counter = 0;
    
    for (int i = 0; i < 128; i++) {
        unsigned char fileName_mem[248];
        unsigned char fileSize_mem[4];

        fread(fileName_mem, 1, 248, disk);

        char fileName_value[248] = {0};
        memcpy(fileName_value, (char*)fileName_mem, 248);
    


        fseek(disk, FAT_SIZE + 256 * i + 248 + 4, SEEK_SET);        // go to last 4 bytes        
        fread(fileSize_mem, 1, 4, disk);

        unsigned int fileSize_value = (fileSize_mem[0]) | (fileSize_mem[1] << 8) | (fileSize_mem[2] << 16) | (fileSize_mem[3] << 24);
        
        if (fileSize_mem[0] == '\0') {
            continue;
        }

        if(fileName_mem[0] == '.') {
            continue;
        }

        FileListEntry entry;
        memset(&entry, 0, sizeof(FileListEntry));
        strncpy(entry.fileName, fileName_value, 248);
        entry.fileSize = fileSize_value;

        ListEntries[counter++] = entry;
    }

    // Helper function to sort the entries by size. 
    // I used a struct to store the file name and size.
    SortBySizeAndPrint(ListEntries, counter);
}


// Rename a file in the disk image.
// It will not change the data portion of the disk image. => Just change FL. 
void Rename(char *srcFileName, char* newFileName) {
    int fl_slot = FindTheFLSlot(srcFileName);
    if(fl_slot == -1) {
        fprintf(stderr,"ERROR : file cannot be found !");
        exit(EXIT_FAILURE);
    }

    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);
    unsigned char zero_name[247] = {0};

    fwrite(zero_name, 247, 1, disk);
    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);

    fwrite(newFileName, strlen(newFileName), 1, disk);

    unsigned char null_terminator = '\0';
    fwrite(&null_terminator, sizeof(char), 1, disk);

    fflush(disk);
}


// Duplicate a file in the disk image.
// Logic is similar to Read function.
void Duplicate(char *srcFileName) {
    
    int fl_slot = FindTheFLSlot(srcFileName);
    if(fl_slot == -1) {
        fprintf(stderr,"ERROR : file cannot be found !");
        exit(EXIT_FAILURE);
    }


    int file_size = ReadSizeOfTheFile(fl_slot);
    int first_block = ReadStartBlockOfTheFile(fl_slot);
    
    int num_req_slot = (file_size + DATA_BLOCK_SIZE - 1) / DATA_BLOCK_SIZE;

    int av_slots = CountAvailableSlots();

    if(num_req_slot > av_slots) {
        fprintf(stderr,"ERROR : not enough memory to duplicate !");
        exit(EXIT_FAILURE);
    }

    // 1 -  Write to List 
    int first_av_fl_slot = FindFirstAvailableFLSlot();
    if (first_av_fl_slot == -1) {
        fprintf(stderr,"ERROR: no more FL slots available!");
        exit(EXIT_FAILURE);
    }

    int first_av_FAT_slot = FindFirstAvailableFATSlot(1);
    if (first_av_FAT_slot == -1) {
        fprintf(stderr,"ERROR: no more FAT slots available!");
        exit(EXIT_FAILURE);
    }
    
    unsigned char new_name[248] = {0};

    strncpy(new_name, srcFileName, sizeof(new_name) - 7);
    
    int end_of_org_name = strlen(new_name);
    unsigned char* suffix = "_copy";

    strncat(new_name, suffix, sizeof(new_name) - end_of_org_name - 1);
    new_name[247] = '\0';    

    WriteToFL(first_av_fl_slot, (unsigned char*)new_name, first_av_FAT_slot,file_size);

    // 2 - Write to FAT and DATA
    // write to FAT next  => Iteratively !
    int req_full_block = (file_size - 1) / DATA_BLOCK_SIZE;
    int remaining_full_block = (file_size - 1) / 512;

    unsigned char* buffer = malloc(file_size);
    if (buffer == NULL) {
        fprintf(stderr,"ERROR: failed to allocate memory for file duplication!");
        exit(EXIT_FAILURE);
    }

    ReadFileToBuffer(first_block, file_size, buffer);
    
    while(1) {
        if(remaining_full_block == 0) {
            WriteToFAT(first_av_FAT_slot, 0xFFFFFFFF);
            size_t last_block_size = (file_size == 0) ? 0 : ((file_size - 1) % DATA_BLOCK_SIZE) + 1;
            WriteToData(first_av_FAT_slot, &buffer[req_full_block * DATA_BLOCK_SIZE], last_block_size);
            break;

        }else {
            int next_av_slot_FAT = FindFirstAvailableFATSlot(first_av_FAT_slot + 1);
            if (next_av_slot_FAT == -1) {
                fprintf(stderr,"ERROR: no more FAT slots!");
                free(buffer);
                exit(EXIT_FAILURE);
            }

            WriteToFAT(first_av_FAT_slot, next_av_slot_FAT);
            WriteToData(first_av_FAT_slot, &buffer[(req_full_block - remaining_full_block) * DATA_BLOCK_SIZE],DATA_BLOCK_SIZE);

            first_av_FAT_slot = next_av_slot_FAT;
            remaining_full_block--;
        }
    }  
    fflush(disk);
}


// Search a file in the disk image.
// say YES or NO
void Search(char *srcFileName) {
    int fl_slot = FindTheFLSlot(srcFileName);
    printf("Searched File : %s\n", srcFileName);
    if(fl_slot == -1) {
        printf("NO! This file does not exist.\n\n");
        exit(EXIT_FAILURE);
    }

    printf("YES! This file exist.\n\n");
}


// Hide a file in the disk image.
// It just put a dot in front of the file name.
void Hide(char *srcFileName) {
    int fl_slot = FindTheFLSlot(srcFileName);
    if(fl_slot == -1) {
        fprintf(stderr,"ERROR : file cannot be found !");
        exit(EXIT_FAILURE);
    }

    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);
    unsigned char zero_name[247] = {0};
    fwrite(zero_name, 247, 1, disk);
        
    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);
    unsigned char* new_name[247] = {0};
    new_name[0] = '.';      // put a dot in front of the file name
    
    strncpy((char *)new_name + 1, srcFileName, sizeof(new_name) - 1);
    
    fwrite(new_name, 247, 1, disk);

    unsigned char null_terminator = '\0';
    fwrite(&null_terminator, sizeof(char), 1, disk);

    fflush(disk);
}


// Unhide a file in the disk image.
// It just remove the dot in front of the file name.
// Then, this file will be visible in the list and sort functions.
void Unhide(char *srcFileName) {
    int fl_slot = FindTheFLSlot(srcFileName);
    if(fl_slot == -1) {
        fprintf(stderr,"ERROR : file cannot be found !");
        exit(EXIT_FAILURE);
    }

    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);
    unsigned char zero_name[247] = {0};
    fwrite(zero_name, 247, 1, disk);
        
    fseek(disk, FAT_SIZE + fl_slot * 256, SEEK_SET);
    unsigned char* new_name[247] = {0};
    
    strncpy((char *)new_name, srcFileName + 1, sizeof(new_name));
    
    fwrite(new_name, 247, 1, disk);

    unsigned char null_terminator = '\0';
    fwrite(&null_terminator, sizeof(char), 1, disk);

    fflush(disk);
}


// Print the content of a File List in the disk image to a text file.
// It will create a file called filelist.txt in the current directory.
void PrintFileList(){
    FILE *output_f = fopen("filelist.txt", "wb");

    WriteFLHeader(output_f);

    for(int i =0; i < 128; i++) {
        fseek(disk, FAT_SIZE + 256 * i, SEEK_SET);
        
        // name
        unsigned char name[248];
        fread(name, 248, 1, disk);
        
        // first block
        unsigned char first_block[4];
        fread(first_block, 4, 1, disk);
        unsigned int first_block_value = (first_block[0]) | (first_block[1] << 8) | (first_block[2] << 16) | (first_block[3] << 24);
        
        // file size
        unsigned char file_size[4];
        fread(file_size, 4, 1, disk);
        unsigned int file_size_value = (file_size[0]) | (file_size[1] << 8) | (file_size[2] << 16) | (file_size[3] << 24);

        if (name[0] == '\0') {
            name[0] = 'N';    
            name[1] = 'U';    
            name[2] = 'L';    
            name[3] = 'L';    
        }

        WriteFLLine(output_f, i, (char*)name, first_block_value, file_size_value);

    }
}


// Print the content of a FAT in the disk image to a text file.
// It will create a file called fat.txt in the current directory.
void PrintFAT() {
    FILE *output_f = fopen("fat.txt", "wb");

    WriteFATHeader(output_f);


    fseek(disk, 0, SEEK_SET);

    for(int i = 0; i < 4096; i++) {
        
        // value
        unsigned char value[4];
        fread(value, 4, 1, disk);
        
        WriteFATLine(output_f, i, (char*)value);
    }
}


// Defragment the disk image.
void Defragment() {
    int total_files = CountFiles();
    if (total_files == 0) return;  // No files to defragment
    
    // Hold metadata of files.
    FileInfo* files = (FileInfo*)malloc(total_files * sizeof(FileInfo));
    
    for (int i = 0; i < total_files; i++) {
        fseek(disk, FAT_SIZE + i * 256, SEEK_SET);
        fread(files[i].name, 1, 248, disk);
        
        unsigned char first_block_mem[4];
        unsigned char fileSize_mem[4];
        
        fread(first_block_mem, 1, 4, disk);
        fread(fileSize_mem, 1, 4, disk);
        
        files[i].first_block = first_block_mem[0] | first_block_mem[1] << 8 | first_block_mem[2] << 16 | first_block_mem[3] << 24 ;
                              
        files[i].size = fileSize_mem[0] | fileSize_mem[1] << 8 | fileSize_mem[2] << 16 | fileSize_mem[3] << 24;
    
        files[i].data = (unsigned char*)malloc(files[i].size);

        ReadFileToBuffer(files[i].first_block, files[i].size, files[i].data);   
    }
     
    FormatFAT();    // We can format, because we have all the data in memory.

    int current_block = 1;

    // Logic is similar to Write function.
    for (int i = 0; i < total_files; i++) {
        WriteToFL(i, files[i].name, current_block, files[i].size);
        
        int blocks_needed = (files[i].size + DATA_BLOCK_SIZE - 1) / DATA_BLOCK_SIZE;
    
        int block_start = current_block;
        for (int j = 0; j < blocks_needed; j++) {
            if (j == blocks_needed - 1) {
                WriteToFAT(current_block, 0xFFFFFFFF);
            } else {
                WriteToFAT(current_block, current_block + 1);
            }
            
            int data_size = (j == blocks_needed - 1 && files[i].size % DATA_BLOCK_SIZE != 0) ? 
                            (files[i].size % DATA_BLOCK_SIZE) : DATA_BLOCK_SIZE;
            
            WriteToData(current_block, &files[i].data[j * DATA_BLOCK_SIZE], data_size);
            
            current_block++;
        }
    }
    
    free(files);
    fflush(disk);
}


////////////////////// Helpers ////////////////////
// Their names are self-explanatory, so I will not burden you with comments.
// I will just label them as debug or core helpers.

// Some of the might not be too useful, but I tried to keep code base READABLE as possible.
// Lots of them used only once. 

// Debug helper
void PrintFromTo(int from, int to) {
    fseek(disk, from, SEEK_SET);

    unsigned char read_buffer[to-from];
    size_t bytesRead = fread(read_buffer, 1, sizeof(read_buffer), disk);

    for (int i = 0; i < bytesRead; ++i)
        printf("%02X ", read_buffer[i]);
    printf("\n");
}

// Debug helper
void PrintAllFileNames() {
    fseek(disk, FAT_SIZE, SEEK_SET);    // go to begining of file list

    for (int i = 0; i < 128; i++) {
        unsigned char entry[256];
        fread(entry, 1, 256, disk);

        char filename[249] = {0};
        memcpy(filename, entry, 249);

        if (filename[0] != '\0') {
            printf("Entry %d: %s\n", i, filename);
        }
    }
}


// Core helper
void PrintListHeader(char* title) {
    printf("%s\n", title);
    printf("+---------------------------+---------------------------+\n");
    printf("|        File Name          +      File Size (bytes)    |\n");
    printf("+---------------------------+---------------------------+\n");

}


// Core helper
void PrintFileNameAndSize(char* fileName, unsigned int fileSize) {
    printf("| %-25s | %-25u |\n", fileName, fileSize);
    printf("+---------------------------+---------------------------+\n");
}

// Core helper
void WriteFLHeader(FILE* dest_file) {
    fseek(dest_file, 0, SEEK_SET);
    
    char header[140] = {0};
    sprintf(header, "%-20s %-40s %-25s %-25s", "Entry", "File Name", "First Block", "File Size");

    fwrite(header, strlen(header), 1, dest_file);
    fflush(dest_file);
}


// Core helper
void WriteFATHeader(FILE* dest_file) {
    fseek(dest_file, 0, SEEK_SET);
    
    char header[50] = {0};
    sprintf(header, "%-20s %-20s", "Entry", "Value");
    
    fwrite(header, strlen(header), 1, dest_file);
    fflush(dest_file);
}


// Core helper
void WriteFLLine(FILE* dest_file, int index, char* file_name, unsigned int *first_block, unsigned int *file_size) {
    char line[256] = {0};

    sprintf(line, "\n%-20d %-40s %-25u %-25u", index, file_name, first_block, file_size);
    fwrite(line, sizeof(char), strlen(line), dest_file);
    
    fflush(dest_file);
}

// Core helper
void WriteFATLine(FILE* dest_file, int index, char* value) {
    char line[100] = {0};
    
    sprintf(line, "\n%-20d 0x %02X %02X %02X %02X", index, (unsigned char)value[0], (unsigned char)value[1], (unsigned char)value[2], (unsigned char)value[3]);
    fwrite(line, sizeof(char), strlen(line), dest_file);
    
    fflush(dest_file);
}

// Core helper
// There were small number of files, so I used bubble sort. => Not efficient, but simple and readable.
void SortBySizeAndPrint(FileListEntry* entries, int end){
    for (int i = 0; i < end - 1; i++) {
        for (int j = 0; j < end - i - 1; j++) {
            if (entries[j].fileSize > entries[j + 1].fileSize) {
                FileListEntry temp;
                memset(&temp, 0, sizeof(FileListEntry));
                strncpy(temp.fileName, entries[j].fileName, 248);
                temp.fileSize = entries[j].fileSize;

                entries[j] = entries[j + 1];
                entries[j + 1] = temp;
            }
        }
    }

    for (int i = 0; i < end; i++) {
        PrintFileNameAndSize(entries[i].fileName, entries[i].fileSize);
    }
}


// Core helper
// Find the first available slot in the File List.
int FindFirstAvailableFLSlot() {
    fseek(disk, FAT_SIZE, SEEK_SET);  

    int cursor = -1;
    for (int i = 0; i < 128; i++) {
        unsigned char entry[256];
        fread(entry, 1, 256, disk);

        if (entry[0] == '\0') {
            cursor = i;
            break;
        }
    }

    return cursor;
}


// Core helper
// Starting from the given slot, find the first available slot in the FAT.
int FindFirstAvailableFATSlot(int from_slot) {
    fseek(disk, 4 * from_slot, SEEK_SET);   

    int cursor = -1;
    for (int i = from_slot; i < 4096; i++) {
        unsigned char entry[4];
        fread(entry, 1, 4, disk);

       if (entry[0] == 0 && entry[1] == 0 && entry[2] == 0 && entry[3] == 0) {
            cursor = i;
            break;
        }
    }

    return cursor;
}


// Core helper
// Count the available slots. => Used for "NOT ENOUGH SPACE" like things.
int CountAvailableSlots() {
    fseek(disk, 0, SEEK_SET);
    
    unsigned char buf[FAT_SIZE];
    fread(buf, 1, FAT_SIZE, disk);

    int freeBlocks = 0;

    for (int i = 0; i < sizeof(buf); i = i + 4){
        // concat 4 bytes here and check whether it is zero or not !
        unsigned int entry = *(unsigned int*)(buf + i);

        if (entry == 0) {
            freeBlocks++;
        }
    }
    
    return freeBlocks;
}

// Core helper
// Used for Defragmentation. => Unaware of written data.
int WriteToEntireDisk(int start, unsigned char* data, int size) {
    fseek(disk, start, SEEK_SET);
    fwrite(data, 1, size, disk);
    fflush(disk);
    return 1;
}



// Core helper
// The Three Horsemen of the Apocalypse - 1
int WriteToFAT(int slot, unsigned int value) {
    fseek(disk, slot * 4, SEEK_SET);  
    fwrite(&value, sizeof(unsigned int), 1, disk);
    fflush(disk);
    return 1;
}

// Core helper
// The Three Horsemen of the Apocalypse - 2
int WriteToFL(int slot, unsigned char* fileName, int block, int fileSize){
    fseek(disk, FAT_SIZE + slot * 256, SEEK_SET);

    fwrite(fileName, 1, strlen(fileName), disk);
    fseek(disk, FAT_SIZE + slot * 256 + 248, SEEK_SET);

    fwrite(&block, sizeof(int), 1, disk);
    fseek(disk, FAT_SIZE + slot * 256 + 252, SEEK_SET);

    fwrite(&fileSize, sizeof(int), 1, disk);
    fflush(disk);
    return 1;
}

// Core helper
// The Three Horsemen of the Apocalypse - 3
int WriteToData(int slot, unsigned char* data, int size){
    fseek(disk, FAT_SIZE + LIST_SIZE + slot * DATA_BLOCK_SIZE, SEEK_SET);
    fwrite(data, 1, size, disk);
    fflush(disk);
    return 1;
}



// Core helper
// It gives the slot number of the file in the File List.
int FindTheFLSlot(char* fileName) {
    fseek(disk, FAT_SIZE, SEEK_SET);    // go to begining of file list

    for (int i = 0; i < 128; i++) {
        unsigned char entry[256];
        fread(entry, 1, 256, disk);
       
        char f_name[249] = {0};
        memcpy(f_name, entry, 249);

        if (strcmp(f_name, fileName) == 0) {
            return i;
        }
    }

    return -1;
}


// Core helper
int DeleteFromFL(int slot){
    fseek(disk, FAT_SIZE + slot * 256 + 248, SEEK_SET);
    unsigned char fat_start[4];
    fread(fat_start, 1, 4, disk);
    
    unsigned int fat_start_value = (fat_start[0]) | (fat_start[1] << 8) | (fat_start[2] << 16) | (fat_start[3] << 24);

    unsigned char zero_buf[256] = {0};
    fseek(disk, FAT_SIZE + slot * 256, SEEK_SET);           // go back to start again!
    fwrite(zero_buf, 1, sizeof(zero_buf), disk);

    return fat_start_value;
}

// Core helper
// As long as you don't encounter a FFFFFF, delete => Like in Linked List!
void DeleteFromFAT(int fat_start) {
    fseek(disk, fat_start * 4, SEEK_SET);

    while(1) {
        uint32_t fat_value_int; 
        fread(&fat_value_int, sizeof(uint32_t), 1, disk);  
        
        if(fat_value_int == 0xFFFFFFFF) {
            fseek(disk, fat_start * 4, SEEK_SET);       // go back again !
            unsigned char zero_buf[4] = {0};
            fwrite(zero_buf, 1, sizeof(zero_buf), disk);
            break;
        }

        // cleaning !
        fseek(disk, fat_start * 4, SEEK_SET);       // go back again !
        unsigned char zero_buf[4] = {0};
        fwrite(zero_buf, 1, sizeof(zero_buf), disk);

        fat_start = fat_value_int;
        fseek(disk, fat_start * 4, SEEK_SET);
    }
}


// Core helper
int ReadStartBlockOfTheFile(int fl_slot) {
    fseek(disk, FAT_SIZE + fl_slot * 256 + 248, SEEK_SET);

    unsigned char start_of_file[4];
    fread(start_of_file, 1, 4, disk);
    
    unsigned int start_value = (start_of_file[0]) | (start_of_file[1] << 8) | (start_of_file[2] << 16) | (start_of_file[3] << 24);

    return start_value;
}

// Core helper
int ReadSizeOfTheFile(int fl_slot) {
    fseek(disk, FAT_SIZE + fl_slot * 256 + 248 + 4, SEEK_SET);

    unsigned char file_length[4];
    fread(file_length, 1, 4, disk);
    
    unsigned int file_length_value = (file_length[0]) | (file_length[1] << 8) | (file_length[2] << 16) | (file_length[3] << 24);

    return file_length_value;
}


// Core helper
int WriteToComputer(char *destPath, int file_size, int first_block) {
    if (file_size <= 0) {
        FILE *dest_file = fopen(destPath, "wb");
        if (dest_file == NULL) {
            return -1;
        }
        fclose(dest_file);
        return 0;
    }

    // no need for seperate write buffers ! Because size of the disk is small.
    unsigned char *buffer = malloc(file_size);

    int total_entry = (file_size + DATA_BLOCK_SIZE - 1) / DATA_BLOCK_SIZE;
    int next_block = first_block;

    for(int i = 0; i<total_entry; i++) {
        // read the current DATA block !
        fseek(disk, FAT_SIZE + LIST_SIZE + (next_block) * DATA_BLOCK_SIZE, SEEK_SET);
        
        int read_amount = i == total_entry - 1 ? (file_size % DATA_BLOCK_SIZE) : DATA_BLOCK_SIZE;

        fread(buffer + i * 512, 1, read_amount, disk);

        // update next_block
        next_block = FindNextEntryInFAT(next_block);
        if(next_block == -1) {
            break;
        }
    }

    
    // write to destination path !
    FILE *dest_file = fopen(destPath, "wb");
    if(dest_file == NULL) {
        free(buffer);
        return -1;
    }

    fseek(dest_file, 0, SEEK_CUR);
    fwrite(buffer, 1, file_size, dest_file);

    fflush(dest_file);

    return 0;
}

// Core helper  => Important one !
int FindNextEntryInFAT(int cur_slot) {
    if(cur_slot == 0xFFFFFFFF){
        return -1;
    }

    fseek(disk, cur_slot * 4, SEEK_SET);
    unsigned char entry[4];
    fread(entry, 1, 4, disk);

    unsigned int next_slot = (entry[0]) | (entry[1] << 8) | (entry[2] << 16) | (entry[3] << 24);

    return next_slot;
} 


// Core helper => Used for Defragmentation
void ReadFileToBuffer(int first_block, int file_size, unsigned char* buffer) {

    int total_entry = (file_size + DATA_BLOCK_SIZE - 1) / DATA_BLOCK_SIZE;
    int next_block = first_block;

    for(int i = 0; i<total_entry; i++) {
        // read the current DATA block !
        fseek(disk, FAT_SIZE + LIST_SIZE + (next_block) * DATA_BLOCK_SIZE, SEEK_SET);
        
        int read_amount = i == total_entry - 1 ? (file_size % DATA_BLOCK_SIZE) : DATA_BLOCK_SIZE;

        fread(buffer + i * DATA_BLOCK_SIZE, 1, read_amount, disk);

        // update next_block
        next_block = FindNextEntryInFAT(next_block);
        if(next_block == -1) {
            break;
        }
    }
}


// Core helper => Used for Defragmentation
int CountFiles() {
    fseek(disk, FAT_SIZE, SEEK_SET);    // go to begining of file list

    int counter = 0;

    for (int i = 0; i < 128; i++) {
        unsigned char entry[256];
        fread(entry, 1, 256, disk);

        if (entry[0] == '\0') {
            continue;
        }
       
        counter++;
    }

    return counter;
}


// Core helper => Used for Defragmentation
void FormatFAT() {
    fseek(disk, 0, SEEK_SET);
    unsigned char fat_zeros[FAT_SIZE] = {0};
    fat_zeros[0] = 0xFF;
    fat_zeros[1] = 0xFF;
    fat_zeros[2] = 0xFF;
    fat_zeros[3] = 0xFF;
    fwrite(fat_zeros, 1, sizeof(fat_zeros), disk);
    
    fflush(disk);
}