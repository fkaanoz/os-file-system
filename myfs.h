#include <stdint.h>

// used for sorting function
typedef struct {
  char fileName[248];
  int fileSize;
} FileListEntry;

// used for defragmentation function.
typedef struct {
  unsigned char name[248];
  unsigned int first_block;
  unsigned int size;
  unsigned char *data;
} FileInfo;


/**
 * @brief 
 * Try to open the disk image file. If it does not exist, create a new one.
 */
void InitFS(char *);


/**
 * @brief 
 * Format the disk image file.
 */
void Format();


/**
 * @brief 
 * Write the content of a file to the disk image.
 * 
 * @param srcPath 
 * @param destFileName 
 */
void Write(char *srcPath, char *destFileName);



/**
 * @brief 
 * Delete a file from the disk image.
 * 
 * @param filename 
 */
void Delete(char *filename);



/**
 * @brief 
 * Read the content of a file from the disk image.
 * 
 * @param srcFileName 
 * @param destPath 
 */
void Read(char *srcFileName, char *destPath);



/**
 * @brief 
 * List the files in the disk image.
 */
void List();


/**
 * @brief 
 * Sort the files in the disk image.
 * It uses struct FileListEntry to store the file name and size.
 */
void Sort();


/**
 * @brief 
 * Rename a file in the disk image.
 * 
 * @param srcFileName 
 * @param newFileName 
 */
void Rename(char *srcFileName, char *newFileName);




/**
 * @brief 
 * Duplicate a file in the disk image.  With _copy suffix !
 * 
 * @param srcFileName 
 */
void Duplicate(char *srcFileName);


/**
 * @brief 
 * Search for a file in the disk image. Gives YES or NO !
 * 
 * @param srcFileName 
 */
void Search(char *srcFileName);


/**
 * @brief 
 * Hide a file in the disk image. It just put a dot in front of the file name.
 * List function will not show the hidden files.
 * @param srcFileName 
 */
void Hide(char *srcFileName);


/**
 * @brief 
 * Unhide a file in the disk image. It just remove the dot in front of the file name.
 * @param srcFileName 
 */
void Unhide(char *srcFileName);

/**
 * @brief 
 * Print the content of a File List in the disk image to a text file.
 * 
 * @param srcFileName 
 */
void PrintFileList();


/**
 * @brief 
 * Print the content of a FAT in the disk image to a text file.
 */
void PrintFAT();


/**
 * @brief 
 * Defragment the disk image.
 * It is a little bit dumb, but it works.
 * It uses buffers to store FL, FAT and data blocks.
 */
void Defragment();



// AUXILARY FUNCTIONS 
// Some of the are for debugging!
// Names are self-explanatory in general.
void PrintFAT(void);
void PrintFromTo(int from, int to);
void PrintAllFileNames(void);
int FindFirstAvailableFLSlot(void);
int FindFirstAvailableFATSlot(int);
int CountAvailableSlots(void);

int WriteToFAT(int slot, unsigned int value);
int WriteToFL(int slot, unsigned char *fileName, int block, int fileSize);
int WriteToData(int slot, unsigned char *data, int size);

int FindTheFLSlot(char *);
int DeleteFromFL(int);
void DeleteFromFAT(int);

int ReadSizeOfTheFile(int);
int ReadStartBlockOfTheFile(int);
int WriteToComputer(char *, int, int);
int FindNextEntryInFAT(int);

void PrintListHeader(char *);
void PrintFileNameAndSize(char *, unsigned int);

void SortBySizeAndPrint(FileListEntry *, int);

void WriteFLHeader(FILE *);
void WriteFLLine(FILE *dest_file, int index, char *file_name,
                 unsigned int *first_block, unsigned int *file_size);

void WriteFATHeader(FILE *);

void WriteFATLine(FILE *dest_file, int index, char *value);

void ReadFileToBuffer(int first_block, int file_size, unsigned char *buffer);

int CountFiles();

int WriteToEntireDisk(int start, unsigned char *data, int size);
void FormatFAT();