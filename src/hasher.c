/* Hasher */

/* Libraries */
#include <dirent.h>
#include <linux/limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <openssl/evp.h>

#define BUFF_SIZE 4096

/* checksum select function */
void checksum_select(char *checksum, FILE *input, char *filename, char *filepath, char *hash_file, int flag_debug)
{
	FILE *hash_fp;					/* file pointer */
	int i;						/* count variable */
	size_t n;					/* checksum buffer */
	char buff[BUFF_SIZE];				/* buffer */
	unsigned int md_len;				/* MD length */
	EVP_MD_CTX *mdctx;				/* MD ctx */
	unsigned char md_value[EVP_MAX_MD_SIZE];	/* MD value */

	hash_fp = fopen(hash_file, "a+");	/* opens hash file */
	if (!hash_fp)
        {
                printf("\nERROR: failed to open hash file\n");
                exit(1);
        }

	mdctx = EVP_MD_CTX_new();	/* Initialize new ctx */
	
	/* md5 */
	if (strcmp(checksum, "md5") == 0)
        {
		const EVP_MD *EVP_md5();
		EVP_DigestInit_ex(mdctx, EVP_md5(), NULL); /* Initializes digest type */
        }

        /* sha1 */
        else if (strcmp(checksum, "sha1") == 0)
        {
		const EVP_MD *EVP_sha1();
		EVP_DigestInit_ex(mdctx, EVP_sha1(), NULL); /* Initializes digest type */      
	}

        /* ripemd160 */
        else if (strcmp(checksum, "ripemd160") == 0)
        {
		const EVP_MD *EVP_ripemd160();
		EVP_DigestInit_ex(mdctx, EVP_ripemd160(), NULL); /* Initializes digest type */          
	}

        /* blake2b512 */
        else if (strcmp(checksum, "blake2b512") == 0)
        {
		const EVP_MD *EVP_blake2b512();
		EVP_DigestInit_ex(mdctx, EVP_blake2b512(), NULL); /* Initializes digest type */        
	}

        /* blake2s256 */
        else if (strcmp(checksum, "blake2s256") == 0)
        {
		const EVP_MD *EVP_blake2s256();
		EVP_DigestInit_ex(mdctx, EVP_blake2s256(), NULL); /* Initializes digest type */       
	}

        /* sha224 */
        else if (strcmp(checksum, "sha224") == 0)
        {
                const EVP_MD *EVP_sha224();
                EVP_DigestInit_ex(mdctx, EVP_sha224(), NULL); /* Initializes digest type */ 
        }

        /* sha256 */
        else if (strcmp(checksum, "sha256") == 0)
        {
                const EVP_MD *EVP_sha256();
                EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL); /* Initializes digest type */ 
        }

        /* sha384 */
        else if (strcmp(checksum, "sha384") == 0)
        {
                const EVP_MD *EVP_sha384();
                EVP_DigestInit_ex(mdctx, EVP_sha384(), NULL); /* Initializes digest type */ 
        }

        /* sha512 */
        else if (strcmp(checksum, "sha512") == 0)
        {
                const EVP_MD *EVP_sha512();
                EVP_DigestInit_ex(mdctx, EVP_sha512(), NULL); /* Initializes digest type */ 
        }

        else
        {
		printf("\nERROR: checksum input is invalid\n"); 		
		exit(1);                                        	
	}

        while ((n = fread(buff, 1, sizeof(buff), input)))
	{
		EVP_DigestUpdate(mdctx, buff, n); /* Add buffer to MD ctx */
	}

	EVP_DigestFinal_ex(mdctx, md_value, &md_len); /* Finalize MD */

	EVP_MD_CTX_free(mdctx); /* Free MD ctx */

        for (i = 0; i < (int)md_len; i++)
	{
		fprintf(hash_fp, "%02x",md_value[i]); /* appends hash to file */
		
		/* debug */
        	if (flag_debug == 1)
        		printf("%02x", md_value[i]); /* prints hash */
        }

	/* debug */
        if (flag_debug == 1)
        	printf("  %s\n", filename); /* appends filename to print hash */

	fputs("  ", hash_fp); 		/* appends space between hash and path */
        fputs(filepath, hash_fp); 	/* appends filepath */
        fputs("\n", hash_fp);
        fclose(hash_fp);		/* closes file */
}

/* recurses directory and then hands off files to checkum_select() */
void directory_recursion(char *filepath, char *checksum, char *hash_file, int flag_debug)
{
	DIR *dir;			/* directory pointer */
	FILE *fp;			/* file pointer */
	struct dirent *ent;		/* dirent object */ 
	char *filename; 		/* file name variable */
	char path_buff[PATH_MAX + 1]; 	/* stores file path */

	dir = opendir(filepath);	/* opens input file path */

	if (!dir)
		return;

	while ((ent = readdir(dir)) != NULL)
	{
		if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0)
		{
			if (ent -> d_type == DT_REG) /* run only for files */
			{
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
				directory_recursion(path_buff, checksum, hash_file, flag_debug);
			
				/* debug */	
				if (flag_debug == 1)
					printf("debug> full path: %s\n", path_buff);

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
				}
				
				/* checksum_select */
				checksum_select(checksum, fp, filename, path_buff, hash_file, flag_debug);

				fclose(fp);	/* closes binary file buffer */
			}
		}	
	}

	closedir(dir);	/* closes directory buffer */
}

/* Hasher function */
/* Hashes files from optichiver and outputs to designated hash file */
void hasher (char *filepath, char *checksum, char *hash_file, int flag_debug)
{
	/* debug */
	if (flag_debug == 1){
		printf("debug> filepath: %s\n", filepath);
		printf("debug> checksum: %s\n", checksum);
		printf("debug> hashfile: %s\n", filepath);
	}

	/* directory_recursion */
	directory_recursion(filepath, checksum, hash_file, flag_debug);
}
