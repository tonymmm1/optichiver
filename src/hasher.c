/* Hasher */

/* Libraries */
#include <dirent.h>
#include <linux/limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <openssl/md5.h>
#include <openssl/sha.h>

#define BUFF_SIZE 4096

/* checksum select function */
void checksum_select(char *checksum, FILE *input, char *filename, int flag_debug)
{
	int i;			/* count variable */
	size_t n;		/* checksum buffer */
	char buff[BUFF_SIZE];	/* buffer */

	/* md5 */
        if (strcmp(checksum, "md5") == 0)
        {
        	MD5_CTX md5_ctx;
        	unsigned char md5_hash[MD5_DIGEST_LENGTH];

        	MD5_Init(&md5_ctx);

        	while ((n = fread(buff, 1, sizeof(buff), input)))
		{
        		MD5_Update(&md5_ctx, buff, n);
		}

        	MD5_Final(md5_hash, &md5_ctx);
        
        	for (i = 0; i < MD5_DIGEST_LENGTH; i++){

			/* debug */
        		if (flag_debug == 1)
        			printf("%02x", md5_hash[i]);
        	}
		
		/* debug */
        	if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        /* sha1 */
        else if (strcmp(checksum, "sha1") == 0)
        {
        	SHA_CTX sha_ctx;
        	unsigned char sha_hash[SHA_DIGEST_LENGTH];

        	SHA1_Init(&sha_ctx);

        	while ((n = fread(buff, 1, sizeof(buff), input)))
        		SHA1_Update(&sha_ctx, buff, n);

        	SHA1_Final(sha_hash, &sha_ctx);

        	for (i = 0; i < SHA_DIGEST_LENGTH; i++){
        		if (flag_debug == 1)
        			printf("%02x", sha_hash[i]);
        	}

		/* debug */
        	if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        /* sha224 */
        else if (strcmp(checksum, "sha224") == 0)
        {
        	SHA256_CTX sha_ctx;
        	unsigned char sha_hash[SHA224_DIGEST_LENGTH];

        	SHA224_Init(&sha_ctx);

        	while ((n = fread(buff, 1, sizeof(buff), input)))
        		SHA224_Update(&sha_ctx, buff, n);	

        	SHA224_Final(sha_hash, &sha_ctx);

        	for (i = 0; i < SHA224_DIGEST_LENGTH; i++){
        		if (flag_debug == 1)
        			printf("%02x", sha_hash[i]);
        	}
		
		/* debug */
        	if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        /* sha256 */
        else if (strcmp(checksum, "sha256") == 0)
        {
        	SHA256_CTX sha_ctx;
        	unsigned char sha_hash[SHA256_DIGEST_LENGTH];

        	SHA256_Init(&sha_ctx);

        	while ((n = fread(buff, 1, sizeof(buff), input)))
        		SHA256_Update(&sha_ctx, buff, n);	

        	SHA256_Final(sha_hash, &sha_ctx);

        	for (i = 0; i < SHA256_DIGEST_LENGTH; i++){
        		if (flag_debug == 1)
        			printf("%02x", sha_hash[i]);
        	}

		/* debug */
        	if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        /* sha384 */
        else if (strcmp(checksum, "sha384") == 0)
        {
        	SHA512_CTX sha_ctx;
        	unsigned char sha_hash[SHA384_DIGEST_LENGTH];
        	
		SHA384_Init(&sha_ctx);
        	
		while ((n = fread(buff, 1, sizeof(buff), input)))
        		SHA384_Update(&sha_ctx, buff, n);	

        	SHA384_Final(sha_hash, &sha_ctx);

        	for (i = 0; i < SHA384_DIGEST_LENGTH; i++){
        		if (flag_debug == 1)
        			printf("%02x", sha_hash[i]);
        	}

		/* debug */
        	if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        /* sha512 */
        else if (strcmp(checksum, "sha512") == 0)
        {
        	SHA512_CTX sha_ctx;
        	unsigned char sha_hash[SHA512_DIGEST_LENGTH];

		SHA512_Init(&sha_ctx);

		while ((n = fread(buff, 1, sizeof(buff), input)))
        		SHA512_Update(&sha_ctx, buff, n);	

        	SHA512_Final(sha_hash, &sha_ctx);

        	for (i = 0; i < SHA512_DIGEST_LENGTH; i++){
        		if (flag_debug == 1)
        			printf("%02x", sha_hash[i]);
        	}

		/* debug */
		if (flag_debug == 1)
        		printf("  %s\n", filename);
        }
        else
        {
		printf("\nERROR: checksum input is invalid\n"); 		
		exit(1);                                        	
	}
}

/* recurses directory and then hands off files to checkum_select() */
void directory_recursion(char *filepath, char *checksum, int flag_debug)
{
	DIR *dir;			/* directory pointer */
	FILE *fp;			/* file pointer */
	struct dirent *ent;		/* dirent object */ 
	char *filename; 		/* file name variable */
	char path_buff[PATH_MAX + 1]; 	/* stores file path */

	/* debug */	
	if (flag_debug == 1)
		printf("debug> opendir\n");

	dir = opendir(filepath);	/* opens input file path */

	if (!dir)
		return;

	while ((ent = readdir(dir)) != NULL)
	{
		if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0)
		{
			/* debug */
			if (flag_debug == 1)
				printf("debug> while loop\n");

			strcpy(path_buff, filepath);		/* copies input_file_path to path_buff */
			strcat(path_buff, "/");			/* appends / to path_buff */
			strcat(path_buff, ent -> d_name);	/* appends file name to path_buff/ */

			/* debug */
			if (flag_debug == 1)
			{
				printf("debug> path: %s\n", path_buff);
				printf("debug> directory_recursion\n");
			}
			
			/* recursive call */
			directory_recursion(path_buff, checksum, flag_debug);
		
			/* debug */	
			if (flag_debug == 1)
				printf("debug> full path: %s\n", path_buff);

			if (flag_debug == 1)
				printf("debug> fopen\n");

			fp = fopen(path_buff, "rb");	/* stores file as binary */

			/* debug */
			if (fp == NULL)
			{
				printf("\nERROR: failed to read binary\n");
				exit(1);
			}

			filename = ent -> d_name;	/* stores just file name */
	
			/* debug */
			if (flag_debug == 1)
			{
				printf("debug> entry: %s\n", ent -> d_name); 
				printf("debug> filename: %s\n", filename);
				printf("debug> checksum_select()\n"); 
			}
			
			/* checksum_select */
			checksum_select(checksum, fp, filename, flag_debug);

			/* debug */
			if (flag_debug == 1)
				printf("debug> fclose\n");

			fclose(fp);	/* closes binary file buffer */
		}	
	}

	/* debug */
	if (flag_debug == 1)
		printf("debug> closedir\n");

	closedir(dir);	/* closes directory buffer */
}

/* Hasher function */
/* Hashes files from optichiver and outputs to designated hash file */
void hasher (char *filepath, char *checksum, /*char *hash_file,*/ int flag_debug)
{
	/* debug */
	if (flag_debug == 1){
		printf("debug> filepath: %s\n", filepath);
		printf("debug> checksum: %s\n", checksum);
		printf("debug> hashfile: %s\n", filepath);
	}

	/* directory_recursion */
	directory_recursion(filepath, checksum, flag_debug);
}
