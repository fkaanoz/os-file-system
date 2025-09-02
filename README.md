## Some Notes : 
0 - myfs.out is created in ubuntu container and copied. 
1 - Before use, you need to FORMAT the disk. 
2 - If there is no a disk image, it will create one for you and format it.
3 - Hide function put a "." in front of the file name. 
4 - For Unhide, you should use this new name. 
(Eg: ./myfs.out test.disk -unhide .test_file)
5 - command_history.txt (in ubuntu_test folder) file contains some command sequence tested on ubuntu. 
6 - All test cases I could think of have also been tested on macOS. (Manually)

## Environment
- The code was tested inside a Docker container using `gcc`.
- A compiled Linux executable is also provided.
- The development system was macOS, but testing was also conducted in Linux.

## Container Details
- **`/etc/issue` Output**:  
  `Debian GNU/Linux 12 \n \l`



## References
- ChatGPT were used to assist with:
  - For some correction. 
  - (Eg. Make this prints look better!, Do some ASCII Art!, How to read a file in C, How to set cursor to a position)
  - Creating and correcting the **Dockerfile**.
  - Drafting and editing this **markdown documentation**.

All external help was supplementary and did not contribute to the core logic of the assignment.