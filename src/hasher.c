/* Hasher */

#define PARALLEL 1

/* Libraries */
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#ifdef PARALLEL
#include <omp.h> 
#endif 
#include <openssl/evp.h>

#define BUFF_SIZE 4096

/* hasher function */
void hasher(char filepath[PATH_MAX + 1], char *checksum, char hashfile[PATH_MAX + 1], int path_abs, int flag_debug)
{
	/* directory Variables */
	DIR *dir;					/* directory pointer */
	struct dirent *ent;				/* dirent object */
	char *filename = "";				/* file name */
	char path_buff[PATH_MAX + 1];			/* file path */

	/* hash variables */
	FILE *hash_fp, *hashfile_fp;			/* file pointer */
	size_t i, n;					/* loop variables */
	char buff[BUFF_SIZE];				/* buffer */
	unsigned int md_len;				/* MD length */
	EVP_MD_CTX *mdctx;				/* MD ctx */
	unsigned char md_value[EVP_MAX_MD_SIZE];	/* MD value */
	
	#ifdef PARALLEL
	#pragma omp parallel private(dir, ent, filename, path_buff, hash_fp, i, n, buff, md_len, mdctx, md_value) shared(filepath, checksum, hashfile, path_abs, flag_debug) 
	#endif

	/* debug */
	if (flag_debug == 1)
		printf("debug> ----hasher() start-----\n");

	dir = opendir(filepath);	/* opens input struct file path */
	if (!dir)
		return;
	
	while ((ent = readdir(dir)) != NULL)
	{
		if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0)
		{
			/* debug */
			if (flag_debug == 1)
			{
				/* print arbitrary line of separation */
				printf("\n-------------------------------------------------------------------------------------------------------------------------------------------------\n");
				printf("%s\n", ent -> d_name);
			}

			/* filepath */
			strcpy(path_buff, filepath);		/* copies filepath to hash struct */
			strcat(path_buff, "/");			/* appends / to hash struct */
			strcat(path_buff, ent -> d_name);	/* appends file name to hash struct/ */
			filename = ent -> d_name;		/* copies file name to hash struct */

			/* debug */
			if (flag_debug == 1)
				printf("\ndebug> hasher()\tfull path: %s\n", path_buff);

			/* recursive call */
			hasher(path_buff, checksum, hashfile, path_abs, flag_debug);
			
			/* debug */
			if (flag_debug == 1)
				printf("debug> hasher()\tentry: %s\n", ent -> d_name);
			
			if (ent->d_type == DT_REG)
			{
				mdctx = EVP_MD_CTX_new();	/* Initialize new ctx */
				hash_fp = fopen(path_buff, "rb"); /* opens file to hash */
				if (hash_fp == NULL)
				{
					printf("\nERROR: failed to open file %s\n", filepath);
					exit(1);
				}

				hashfile_fp = fopen(hashfile, "a+"); /* opens hashfile */
				if (hashfile_fp == NULL)
				{
					printf("\nERROR: failed to open file %s\n", hashfile);
					exit(1);
				}

				/* checksum select */	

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
					printf("\nERROR: checksum input is invalid %s\n", checksum); 		
					exit(1);                                        	
				}

				while ((n = fread(buff, 1, sizeof(buff), hash_fp)))
					EVP_DigestUpdate(mdctx, buff, n); /* Add buffer to MD ctx */

				EVP_DigestFinal_ex(mdctx, md_value, &md_len); /* Finalize MD */

				EVP_MD_CTX_free(mdctx); /* Free MD ctx */

				for (i = 0; i < md_len; i++)
				{
					fprintf(hashfile_fp, "%02x",md_value[i]); /* appends hash to file */
					
					/* debug */
					if (flag_debug == 1)
						printf("%02x", md_value[i]); /* prints hash */
				}

				/* debug */
				if (flag_debug == 1)
					printf("  %s\n", filename); /* appends filename to print hash */

				fputs("  ", hashfile_fp); 	/* appends space between hash and path */
				/* absolute path */
				if (path_abs == 1)
					fputs(path_buff, hashfile_fp);/* appends filename */
				/* relative path */
				else if (path_abs == 0)
					fputs(filename, hashfile_fp);	
				fputs("\n", hashfile_fp);

				fclose(hash_fp);		/* closes file */
				fclose(hashfile_fp);		/* closes file */
			}

			if (flag_debug == 1)
				/* print arbitrary line of separation */
				printf("-------------------------------------------------------------------------------------------------------------------------------------------------\n");
		}
	}
	closedir(dir);	/* close directory */

	/* debug */
	if (flag_debug == 1)
		printf("debug> -----hash() end-----\n");
}

/* output hasher function */
void output_hasher(char filepath[PATH_MAX + 1], char *checksum, int flag_debug)
{
	DIR *dir;				/* directory pointer */
	struct dirent *ent;			/* dirent obj */
	char	path_buff[PATH_MAX + 1],	/* file path */
		output_path[PATH_MAX + 1];	/* output file path */

	dir = opendir(filepath);	/* opens file path */
	if (!dir)
		return;

	while ((ent = readdir(dir)) != NULL)
	{
		if(ent->d_type == DT_DIR && strcmp(ent->d_name, ".") != 0  && strcmp(ent->d_name, "..") != 0)
		{
			/* builds path string */
			strcpy(path_buff, filepath);
			strcat(path_buff, "/");
			strcat(path_buff, ent -> d_name);
			/* builds hash file string */
			strcpy(output_path, path_buff);
			strcat(output_path, "/");
			strcat(output_path, "hashes.txt");
			file_header(output_path);
			
			/* hash call */
			hasher(path_buff, checksum, output_path, 0, flag_debug);
		}
	}
	closedir(dir); /* close directory */
}
