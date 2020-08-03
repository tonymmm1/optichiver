[![Build Status](https://drone.magnatox.com/api/badges/tonymmm1/optichiver/status.svg?ref=refs/heads/c_optichiver)](https://drone.magnatox.com/tonymmm1/optichiver)

# Release: 0.0.2
## C_Optichiver

C program for splitting image files into separate directories according to specified disc size and hashes files.

### Dependencies:

- Unix/Linux 
- [exiv2](https://www.exiv2.org/)
- [OpenSSL Headers 1.1.0+](https://openssl.org)

### Build: 

```
make
```

### Usage:

```
chmod +x optichiver
./optichiver -h
```

#### Default options

```
./optichiver --input PATH --output PATH --size DVD --label disk --hash --checksum md5 --hashfile PATH 
```

### Optichiver cli:

```
Optichiver: Script for backing up to optical discs
Usage: optichiver [options] ...
	-h,--help		Show this help message
	--input PATH		Input path
	--output PATH		Output path
	--skipcheck		Skip system file check
	--size SIZE		Disc size:
				  DVD		4.7GB(default)
				  DVD-DL	9.4GB
				  BD		25GB
				  BD-DL		50GB
				  BD-QL		1000GB
				  (INT)		(INT)B	Requires custom flag
	--custom		Custom size
	--label LABEL		Set disc label prefix
	--format FORMAT		Output file format
				  YMD  /label/year/month/day/image.jpg
				  YM   /label/year/month/image.jpg
				  Y    /label/year/image.jpg
				  NONE(default)	/label/image.jpg
	--hash			Enable hashing
	--checksum CHECKSUM	Checksum algorithms:
				  md5
				  sha1
				  ripemd160
				  blake2b512
				  blake2s256
				  sha224
				  sha256
				  sha384
				  sha512
	--hashfile PATH		File for storing hashes of all input files
	--verbose		Increase output verbosity
```
