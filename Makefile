PROJECT_NAME 	:= EE442_2375434_PA2
MAIN_FILE		:= main
FS_SIZE			:= 2146304


build: rm
	gcc ${MAIN_FILE}.c myfs.c -o ${PROJECT_NAME}.out 

rm:
	rm -rf ${PROJECT_NAME}* ${PROJECT_NAME}.out

exec:
	./${PROJECT_NAME}.out

clean:
	rm -rf ${PROJECT_NAME}* ${PROJECT_NAME}

create-image:
	dd if=/dev/zero of=disk.image bs=${FS_SIZE} count=1

delete-image:
	rm disk.image