#include <stdio.h>
#include <limits.h>
#include <sys/statvfs.h>

int freespace_checker(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1], int flag_debug)
{
	size_t input_size, output_avail;	
	struct statvfs input_statvfs, output_statvfs;
        if (statvfs(input_file_path, &input_statvfs) != 0)
                return 1;
	if (statvfs(output_file_path, &output_statvfs) != 0)
		return 1;
	
	input_size = input_statvfs.f_blocks - input_statvfs.f_bfree;
	output_avail = output_statvfs.f_bavail * output_statvfs.f_bsize;

	if (flag_debug == 1)
	{
		printf("debug> freespace_checker()\t path: %s\t size:\t%ld bytes\n", input_file_path, input_size);
		printf("debug> freespace_checker()\t path: %s\tavail:\t%ld bytes\n", output_file_path, output_avail);
	}

	if (output_avail > input_size)
		return 0;
	else
		return 1;	
}	
