/*
 * Library file type test program
 *
 * Copyright (C) 2010-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <common.h>
#include <byte_stream.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>
#include <wide_string.h>

#include <stddef.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "nsfdb_test_functions.h"
#include "nsfdb_test_getopt.h"
#include "nsfdb_test_libbfio.h"
#include "nsfdb_test_libcerror.h"
#include "nsfdb_test_libclocale.h"
#include "nsfdb_test_libnsfdb.h"
#include "nsfdb_test_libuna.h"
#include "nsfdb_test_macros.h"
#include "nsfdb_test_memory.h"
#include "nsfdb_test_system.h"
#include "nsfdb_test_unused.h"

#include "../libnsfdb/nsfdb_bucket.h"
#include "../libnsfdb/nsfdb_bucket_descriptor_block.h"
#include "../libnsfdb/nsfdb_database_header.h"
#include "../libnsfdb/nsfdb_note.h"
#include "../libnsfdb/nsfdb_rrv_bucket.h"
#include "../libnsfdb/nsfdb_superblock.h"

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )
#include "../libnsfdb/libnsfdb_bucket.h"
#include "../libnsfdb/libnsfdb_bucket_list.h"
#include "../libnsfdb/libnsfdb_file.h"
#include "../libnsfdb/libnsfdb_io_handle.h"
#include "../libnsfdb/libnsfdb_libcdata.h"
#include "../libnsfdb/libnsfdb_note.h"
#include "../libnsfdb/libnsfdb_note_value.h"
#endif

#if !defined( LIBNSFDB_HAVE_BFIO )

/* Opens a file using a Basic File IO (bfio) handle
 * Returns 1 if successful or -1 on error
 */
LIBNSFDB_EXTERN \
int libnsfdb_file_open_file_io_handle(
     libnsfdb_file_t *file,
     libbfio_handle_t *file_io_handle,
     int access_flags,
     libnsfdb_error_t **error );

/* Determines if a file contains a NSF database file signature using a Basic File IO (bfio) handle
 * Returns 1 if true, 0 if not or -1 on error
 */
LIBNSFDB_EXTERN \
int libnsfdb_check_file_signature_file_io_handle(
     libbfio_handle_t *file_io_handle,
     libnsfdb_error_t **error );

#endif /* !defined( LIBNSFDB_HAVE_BFIO ) */

#if defined( HAVE_WIDE_SYSTEM_CHARACTER ) && SIZEOF_WCHAR_T != 2 && SIZEOF_WCHAR_T != 4
#error Unsupported size of wchar_t
#endif

/* Define to make nsfdb_test_file generate verbose output
#define NSFDB_TEST_FILE_VERBOSE
 */

/* The offsets of the structures in the synthetic file
 */
#define NSFDB_TEST_FILE_BDB_OFFSET			0x0800
#define NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET		0x0a00
#define NSFDB_TEST_FILE_NON_DATA_RRV_BUCKET_OFFSET	0x0c00
#define NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET		0x0900
#define NSFDB_TEST_FILE_NON_SUMMARY_BUCKET_OFFSET	0x0b00
#define NSFDB_TEST_FILE_SUPERBLOCK_OFFSET		0x0d00

#define NSFDB_TEST_FILE_DATA_SIZE			32768

/* The size of the uncompressed superblock data: summary bucket descriptor page,
 * non-summary bucket descriptor page, 1 bitmap descriptor and an initial RRV bucket
 */
#define NSFDB_TEST_FILE_SUPERBLOCK_DATA_SIZE		( 8206 + 8198 + 20 + 256 )

/* The size of the buffer for the uncompressed bucket descriptor block data:
 * at most 40 RRV bucket descriptors
 */
#define NSFDB_TEST_FILE_BDB_DATA_SIZE			( 40 * 8 )

typedef struct nsfdb_test_file_io_handle nsfdb_test_file_io_handle_t;

struct nsfdb_test_file_io_handle
{
	uint8_t *data;
	size_t data_size;
	off64_t offset;
	int is_open;
	int fail_open;
	int fail_close;
	int fail_is_open;

	/* The number of calls that succeed before the function fails, -1 to never fail
	 */
	int number_of_reads_before_fail;
	int number_of_get_size_before_fail;

	/* Value to indicate a read or get size has failed
	 */
	int has_failed;
};

static uint8_t nsfdb_test_file_data[ NSFDB_TEST_FILE_DATA_SIZE ];
static uint8_t nsfdb_test_file_superblock_data[ NSFDB_TEST_FILE_SUPERBLOCK_DATA_SIZE ];
static uint8_t nsfdb_test_file_bdb_data[ NSFDB_TEST_FILE_BDB_DATA_SIZE ];

/* Opens the test file IO handle
 * Returns 1 if successful or -1 on error
 */
int nsfdb_test_file_io_handle_open(
     nsfdb_test_file_io_handle_t *io_handle,
     int access_flags NSFDB_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( access_flags )
	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( io_handle->fail_open != 0 )
	{
		return( -1 );
	}
	io_handle->is_open = 1;
	io_handle->offset  = 0;

	return( 1 );
}

/* Closes the test file IO handle
 * Returns 0 if successful or -1 on error
 */
int nsfdb_test_file_io_handle_close(
     nsfdb_test_file_io_handle_t *io_handle,
     libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( io_handle->fail_close != 0 )
	{
		return( -1 );
	}
	io_handle->is_open = 0;

	return( 0 );
}

/* Reads from the test file IO handle
 * Returns the number of bytes read or -1 on error
 */
ssize_t nsfdb_test_file_io_handle_read(
         nsfdb_test_file_io_handle_t *io_handle,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	size_t data_index = 0;

	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( io_handle->number_of_reads_before_fail == 0 )
	{
		io_handle->has_failed = 1;

		return( -1 );
	}
	else if( io_handle->number_of_reads_before_fail > 0 )
	{
		io_handle->number_of_reads_before_fail--;
	}
	if( (size64_t) io_handle->offset >= (size64_t) io_handle->data_size )
	{
		return( 0 );
	}
	if( size > ( io_handle->data_size - (size_t) io_handle->offset ) )
	{
		size = io_handle->data_size - (size_t) io_handle->offset;
	}
	/* Do not use memory_copy so that tests with memcpy failing only affect the library
	 */
	for( data_index = 0;
	     data_index < size;
	     data_index++ )
	{
		buffer[ data_index ] = io_handle->data[ io_handle->offset + data_index ];
	}
	io_handle->offset += size;

	return( (ssize_t) size );
}

/* Seeks an offset in the test file IO handle
 * Returns the offset if successful or -1 on error
 */
off64_t nsfdb_test_file_io_handle_seek_offset(
         nsfdb_test_file_io_handle_t *io_handle,
         off64_t offset,
         int whence,
         libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( whence == SEEK_CUR )
	{
		offset += io_handle->offset;
	}
	else if( whence == SEEK_END )
	{
		offset += (off64_t) io_handle->data_size;
	}
	io_handle->offset = offset;

	return( offset );
}

/* Determines if the test file IO handle is open
 * Returns 1 if open, 0 if not or -1 on error
 */
int nsfdb_test_file_io_handle_is_open(
     nsfdb_test_file_io_handle_t *io_handle,
     libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( io_handle->fail_is_open != 0 )
	{
		return( -1 );
	}
	return( io_handle->is_open );
}

/* Retrieves the size of the test file IO handle
 * Returns 1 if successful or -1 on error
 */
int nsfdb_test_file_io_handle_get_size(
     nsfdb_test_file_io_handle_t *io_handle,
     size64_t *size,
     libcerror_error_t **error NSFDB_TEST_ATTRIBUTE_UNUSED )
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( error )

	if( io_handle->number_of_get_size_before_fail == 0 )
	{
		io_handle->has_failed = 1;

		return( -1 );
	}
	else if( io_handle->number_of_get_size_before_fail > 0 )
	{
		io_handle->number_of_get_size_before_fail--;
	}
	*size = (size64_t) io_handle->data_size;

	return( 1 );
}

/* Compresses data as literals only, followed by the end of data marker
 * Returns the size of the compressed data
 */
size_t nsfdb_test_file_compress(
        uint8_t *compressed_data,
        const uint8_t *data,
        size_t data_size )
{
	size_t bit_index  = 0;
	size_t data_index = 0;
	uint32_t value    = 0;
	int bit_count     = 0;

	/* The first 3 bits must contain a value larger than 3
	 */
	compressed_data[ 0 ] = 0x06;
	bit_index            = 3;

	for( data_index = 0;
	     data_index <= data_size;
	     data_index++ )
	{
		if( data_index < data_size )
		{
			/* A 0-bit followed by the literal byte
			 */
			value     = (uint32_t) data[ data_index ] << 1;
			bit_count = 9;
		}
		else
		{
			/* The bits 1, 0, 7 x 0, 1 and 8 x 1 represent the end of data
			 */
			value     = 0x0003fe01UL;
			bit_count = 18;
		}
		while( bit_count > 0 )
		{
			if( ( bit_index % 8 ) == 0 )
			{
				compressed_data[ bit_index / 8 ] = 0;
			}
			compressed_data[ bit_index / 8 ] |= (uint8_t) ( ( value & 0x01 ) << ( bit_index % 8 ) );

			value >>= 1;
			bit_index++;
			bit_count--;
		}
	}
	data_index = ( bit_index + 7 ) / 8;

	compressed_data[ data_index++ ] = 0;
	compressed_data[ data_index++ ] = 0;

	return( data_index );
}

/* Calculates a little-endian XOR-32 checksum
 */
uint32_t nsfdb_test_file_checksum(
          const uint8_t *data,
          size_t data_size,
          uint32_t checksum )
{
	size_t data_index = 0;

	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		checksum ^= (uint32_t) data[ data_index ] << ( 8 * ( data_index % 4 ) );
	}
	return( checksum );
}

/* Writes the compressed data, footer and checksum of the superblock
 */
void nsfdb_test_file_build_superblock(
      size_t uncompressed_data_size )
{
	nsfdb_superblock_footer_t *footer = NULL;
	nsfdb_superblock_header_t *header = NULL;
	uint8_t *compressed_data          = NULL;
	size_t compressed_data_size       = 0;
	uint32_t checksum                 = 0;

	header          = (nsfdb_superblock_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET ] );
	compressed_data = &( nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + sizeof( nsfdb_superblock_header_t ) ] );

	/* The first 4 bytes of the compressed data are not used
	 */
	compressed_data_size = 4 + nsfdb_test_file_compress(
	                            &( compressed_data[ 4 ] ),
	                            nsfdb_test_file_superblock_data,
	                            uncompressed_data_size );

	checksum = nsfdb_test_file_checksum(
	            compressed_data,
	            compressed_data_size,
	            0 );

	footer = (nsfdb_superblock_footer_t *) &( compressed_data[ compressed_data_size ] );

	byte_stream_copy_from_uint32_little_endian(
	 footer->checksum,
	 checksum );

	byte_stream_copy_from_uint32_little_endian(
	 header->uncompressed_size,
	 (uint32_t) uncompressed_data_size );

	byte_stream_copy_from_uint32_little_endian(
	 header->size,
	 (uint32_t) ( sizeof( nsfdb_superblock_header_t ) + compressed_data_size + sizeof( nsfdb_superblock_footer_t ) ) );
}

/* Writes the checksum of the bucket descriptor block header
 */
void nsfdb_test_file_set_bdb_header_checksum(
      void )
{
	nsfdb_bucket_descriptor_block_header_t *header = NULL;
	uint32_t checksum                              = 0;

	header = (nsfdb_bucket_descriptor_block_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET ] );

	checksum = nsfdb_test_file_checksum(
	            (uint8_t *) header,
	            sizeof( nsfdb_bucket_descriptor_block_header_t ) - 12,
	            0 );

	checksum = nsfdb_test_file_checksum(
	            header->unknown3,
	            8,
	            checksum );

	byte_stream_copy_from_uint32_little_endian(
	 header->checksum,
	 checksum );
}

/* Writes the compressed data, footer and checksums of the bucket descriptor block
 */
void nsfdb_test_file_build_bdb(
      size_t uncompressed_data_size )
{
	nsfdb_bucket_descriptor_block_footer_t *footer = NULL;
	nsfdb_bucket_descriptor_block_header_t *header = NULL;
	uint8_t *compressed_data                       = NULL;
	size_t compressed_data_size                    = 0;
	uint32_t checksum                              = 0;

	header          = (nsfdb_bucket_descriptor_block_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET ] );
	compressed_data = &( nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET + sizeof( nsfdb_bucket_descriptor_block_header_t ) ] );

	compressed_data_size = 4 + nsfdb_test_file_compress(
	                            &( compressed_data[ 4 ] ),
	                            nsfdb_test_file_bdb_data,
	                            uncompressed_data_size );

	checksum = nsfdb_test_file_checksum(
	            compressed_data,
	            compressed_data_size,
	            0 );

	footer = (nsfdb_bucket_descriptor_block_footer_t *) &( compressed_data[ compressed_data_size ] );

	byte_stream_copy_from_uint32_little_endian(
	 footer->checksum,
	 checksum );

	byte_stream_copy_from_uint32_little_endian(
	 header->uncompressed_size,
	 (uint32_t) uncompressed_data_size );

	byte_stream_copy_from_uint32_little_endian(
	 header->size,
	 (uint32_t) ( sizeof( nsfdb_bucket_descriptor_block_header_t ) + compressed_data_size + sizeof( nsfdb_bucket_descriptor_block_footer_t ) ) );

	nsfdb_test_file_set_bdb_header_checksum();
}

/* Writes a bucket that contains a single slot
 */
void nsfdb_test_file_build_bucket(
      size_t bucket_offset,
      const uint8_t *slot_data,
      size_t slot_data_size )
{
	nsfdb_bucket_header_t *header = NULL;
	uint8_t *bucket_data          = NULL;
	size_t data_index             = 0;

	bucket_data = &( nsfdb_test_file_data[ bucket_offset ] );
	header      = (nsfdb_bucket_header_t *) bucket_data;

	header->signature   = 0x02;
	header->header_size = 0x42;

	byte_stream_copy_from_uint32_little_endian(
	 header->size,
	 (uint32_t) 256 );

	byte_stream_copy_from_uint32_little_endian(
	 header->number_of_slots,
	 (uint32_t) 1 );

	for( data_index = 0;
	     data_index < slot_data_size;
	     data_index++ )
	{
		bucket_data[ 66 + data_index ] = slot_data[ data_index ];
	}
	/* The slot index is stored at the end of the bucket: offset and size
	 */
	byte_stream_copy_from_uint16_little_endian(
	 &( bucket_data[ 252 ] ),
	 (uint16_t) 66 );

	byte_stream_copy_from_uint16_little_endian(
	 &( bucket_data[ 254 ] ),
	 (uint16_t) slot_data_size );
}

/* Writes a RRV bucket, that contains a single bucket slot identifier if initial_rrv_identifier is not 0
 */
void nsfdb_test_file_build_rrv_bucket(
      uint8_t *rrv_bucket_data,
      uint32_t initial_rrv_identifier )
{
	nsfdb_rrv_bucket_header_t *header = NULL;
	uint32_t checksum                 = 0;

	header = (nsfdb_rrv_bucket_header_t *) rrv_bucket_data;

	header->signature   = 0x06;
	header->header_size = 0x20;

	byte_stream_copy_from_uint32_little_endian(
	 header->initial_rrv_identifier,
	 initial_rrv_identifier );

	if( initial_rrv_identifier != 0 )
	{
		/* Summary bucket: 1, slot: 1
		 */
		byte_stream_copy_from_uint32_little_endian(
		 &( rrv_bucket_data[ 32 ] ),
		 (uint32_t) 0x80000001UL );

		byte_stream_copy_from_uint32_little_endian(
		 &( rrv_bucket_data[ 36 ] ),
		 (uint32_t) 1 );
	}
	checksum = nsfdb_test_file_checksum(
	            &( rrv_bucket_data[ 32 ] ),
	            256 - 32,
	            0 );

	byte_stream_copy_from_uint32_little_endian(
	 header->checksum,
	 checksum );
}

/* Creates a synthetic NSF database file with 1 data note and 1 non-data note
 * Returns the size of the file data or 0 on error
 */
size_t nsfdb_test_file_build(
        void )
{
	uint8_t note_data[ 160 ];

	nsfdb_bucket_descriptor_block_header_t *bdb_header = NULL;
	nsfdb_database_information_t *information          = NULL;
	nsfdb_database_information2_t *information2        = NULL;
	nsfdb_note_header_t *note_header                   = NULL;
	nsfdb_superblock_header_t *superblock_header       = NULL;
	uint8_t *data                                      = NULL;
	size_t information2_offset                         = 0;
	size_t note_data_offset                            = 0;
	size_t superblock_size                             = 0;

	if( ( memory_set(
	       nsfdb_test_file_data,
	       0,
	       NSFDB_TEST_FILE_DATA_SIZE ) == NULL )
	 || ( memory_set(
	       nsfdb_test_file_superblock_data,
	       0,
	       NSFDB_TEST_FILE_SUPERBLOCK_DATA_SIZE ) == NULL )
	 || ( memory_set(
	       nsfdb_test_file_bdb_data,
	       0,
	       NSFDB_TEST_FILE_BDB_DATA_SIZE ) == NULL )
	 || ( memory_set(
	       note_data,
	       0,
	       160 ) == NULL ) )
	{
		return( 0 );
	}
	/* The file header and database header
	 */
	nsfdb_test_file_data[ 0 ] = 0x1a;

	byte_stream_copy_from_uint32_little_endian(
	 &( nsfdb_test_file_data[ 2 ] ),
	 (uint32_t) 1024 );

	information = (nsfdb_database_information_t *) &( nsfdb_test_file_data[ 6 ] );

	byte_stream_copy_from_uint32_little_endian(
	 information->format_version,
	 (uint32_t) 0x0000002bUL );

	byte_stream_copy_from_uint16_little_endian(
	 information->rrv_bucket_size,
	 (uint16_t) 256 );

	information2_offset = 6 + sizeof( nsfdb_database_information_t )
	                    + sizeof( nsfdb_database_replication_information_t )
	                    + sizeof( nsfdb_database_header_t );

	information2 = (nsfdb_database_information2_t *) &( nsfdb_test_file_data[ information2_offset ] );

	byte_stream_copy_from_uint32_little_endian(
	 information2->superblock1_position,
	 (uint32_t) ( NSFDB_TEST_FILE_SUPERBLOCK_OFFSET >> 8 ) );

	byte_stream_copy_from_uint32_little_endian(
	 information2->bucket_descriptor_block1_position,
	 (uint32_t) ( NSFDB_TEST_FILE_BDB_OFFSET >> 8 ) );

	byte_stream_copy_from_uint32_little_endian(
	 information2->bucket_descriptor_block1_size,
	 (uint32_t) 256 );

	/* The bucket descriptor block: data and non-data RRV bucket descriptors
	 */
	data = nsfdb_test_file_bdb_data;

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 0 ] ),
	 (uint32_t) ( NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET >> 8 ) );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 4 ] ),
	 (uint32_t) 0x00000100UL );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 8 ] ),
	 (uint32_t) ( NSFDB_TEST_FILE_NON_DATA_RRV_BUCKET_OFFSET >> 8 ) | 1 );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 12 ] ),
	 (uint32_t) 0x00000200UL );

	/* The UNK table: 2 entries of 10 bytes, 4 unknown bytes and the text "AB"
	 */
	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 16 + 4 ] ),
	 (uint16_t) 1 );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 26 ] ),
	 (uint32_t) 1 );

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 30 ] ),
	 (uint16_t) 1 );

	data[ 40 ] = (uint8_t) 'A';
	data[ 41 ] = (uint8_t) 'B';

	bdb_header = (nsfdb_bucket_descriptor_block_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET ] );

	bdb_header->signature[ 0 ]        = 0x01;
	bdb_header->version[ 0 ]          = 0x02;
	bdb_header->compression_type[ 0 ] = 0x01;

	byte_stream_copy_from_uint32_little_endian(
	 bdb_header->number_of_unique_name_keys,
	 (uint32_t) 2 );

	byte_stream_copy_from_uint32_little_endian(
	 bdb_header->unique_name_key_text_size,
	 (uint32_t) 2 );

	byte_stream_copy_from_uint32_little_endian(
	 bdb_header->number_of_rrv_bucket_descriptors,
	 (uint32_t) 2 );

	nsfdb_test_file_build_bdb(
	 42 );

	/* The RRV buckets
	 */
	nsfdb_test_file_build_rrv_bucket(
	 &( nsfdb_test_file_data[ NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET ] ),
	 0x00000100UL );

	nsfdb_test_file_build_rrv_bucket(
	 &( nsfdb_test_file_data[ NSFDB_TEST_FILE_NON_DATA_RRV_BUCKET_OFFSET ] ),
	 0x00000200UL );

	/* The note: a summary value of 4 bytes and a non-summary value
	 */
	note_header = (nsfdb_note_header_t *) note_data;

	note_data_offset = sizeof( nsfdb_note_header_t ) + ( 2 * sizeof( nsfdb_note_item_t ) ) + 4;

	byte_stream_copy_from_uint16_little_endian(
	 note_header->signature,
	 (uint16_t) 0x0004 );

	byte_stream_copy_from_uint32_little_endian(
	 note_header->size,
	 (uint32_t) note_data_offset );

	byte_stream_copy_from_uint16_little_endian(
	 note_header->note_class,
	 (uint16_t) 0x0001 );

	byte_stream_copy_from_uint16_little_endian(
	 note_header->number_of_note_items,
	 (uint16_t) 2 );

	/* Non-summary bucket: 1, slot: 1
	 */
	byte_stream_copy_from_uint32_little_endian(
	 note_header->non_summary_data_identifier,
	 (uint32_t) 0x81000001UL );

	data = &( note_data[ sizeof( nsfdb_note_header_t ) ] );

	/* Item: UNK table index 0, field flags: summary, data size: 4
	 */
	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 2 ] ),
	 (uint16_t) 0x0004 );

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 4 ] ),
	 (uint16_t) 4 );

	/* Item: UNK table index 1, not a summary value
	 */
	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 8 ] ),
	 (uint16_t) 1 );

	data[ 16 ] = 0x01;
	data[ 17 ] = 0x02;
	data[ 18 ] = 0x03;
	data[ 19 ] = 0x04;

	nsfdb_test_file_build_bucket(
	 NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET,
	 note_data,
	 note_data_offset );

	nsfdb_test_file_build_bucket(
	 NSFDB_TEST_FILE_NON_SUMMARY_BUCKET_OFFSET,
	 note_data,
	 4 );

	/* The superblock data: 1 summary and 1 non-summary bucket descriptor
	 */
	byte_stream_copy_from_uint32_little_endian(
	 &( nsfdb_test_file_superblock_data[ 224 ] ),
	 (uint32_t) ( NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET >> 8 ) );

	byte_stream_copy_from_uint32_little_endian(
	 &( nsfdb_test_file_superblock_data[ 8206 + 70 ] ),
	 (uint32_t) ( NSFDB_TEST_FILE_NON_SUMMARY_BUCKET_OFFSET >> 8 ) );

	nsfdb_test_file_build_rrv_bucket(
	 &( nsfdb_test_file_superblock_data[ 8206 + 8198 + 20 ] ),
	 0 );

	superblock_header = (nsfdb_superblock_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET ] );

	superblock_header->signature[ 0 ]                                   = 0x0e;
	superblock_header->compression_type[ 0 ]                            = 0x01;
	superblock_header->number_of_summary_buckets[ 0 ]                   = 1;
	superblock_header->number_of_non_summary_buckets[ 0 ]               = 1;
	superblock_header->number_of_bitmaps[ 0 ]                           = 1;
	superblock_header->bitmap_size[ 0 ]                                 = 1;
	superblock_header->data_note_identifier_table_size[ 0 ]             = 1;
	superblock_header->modified_note_log_size[ 0 ]                      = 1;
	superblock_header->folder_directory_object_size[ 0 ]                = 1;
	superblock_header->number_of_summary_bucket_descriptor_pages[ 0 ]   = 1;
	superblock_header->number_of_non_summary_bucket_descriptor_pages[ 0 ] = 1;

	byte_stream_copy_from_uint32_little_endian(
	 superblock_header->rrv_bucket_size,
	 (uint32_t) 256 );

	nsfdb_test_file_build_superblock(
	 NSFDB_TEST_FILE_SUPERBLOCK_DATA_SIZE );

	byte_stream_copy_to_uint32_little_endian(
	 superblock_header->size,
	 superblock_size );

	byte_stream_copy_from_uint32_little_endian(
	 information2->superblock1_size,
	 (uint32_t) superblock_size );

	byte_stream_copy_from_uint32_little_endian(
	 information->file_size,
	 (uint32_t) ( ( NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + superblock_size + 255 ) >> 8 ) );

	return( NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + superblock_size );
}

/* Creates a file IO handle that reads the test file data
 * Returns 1 if successful or -1 on error
 */
int nsfdb_test_file_io_handle_initialize(
     libbfio_handle_t **file_io_handle,
     nsfdb_test_file_io_handle_t *io_handle,
     size_t data_size,
     libcerror_error_t **error )
{
	if( memory_set(
	     io_handle,
	     0,
	     sizeof( nsfdb_test_file_io_handle_t ) ) == NULL )
	{
		return( -1 );
	}
	io_handle->data                           = nsfdb_test_file_data;
	io_handle->data_size                      = data_size;
	io_handle->number_of_reads_before_fail    = -1;
	io_handle->number_of_get_size_before_fail = -1;

	return( libbfio_handle_initialize(
	         file_io_handle,
	         (intptr_t *) io_handle,
	         NULL,
	         NULL,
	         (int (*)(intptr_t *, int, libcerror_error_t **)) &nsfdb_test_file_io_handle_open,
	         (int (*)(intptr_t *, libcerror_error_t **)) &nsfdb_test_file_io_handle_close,
	         (ssize_t (*)(intptr_t *, uint8_t *, size_t, libcerror_error_t **)) &nsfdb_test_file_io_handle_read,
	         NULL,
	         (off64_t (*)(intptr_t *, off64_t, int, libcerror_error_t **)) &nsfdb_test_file_io_handle_seek_offset,
	         NULL,
	         (int (*)(intptr_t *, libcerror_error_t **)) &nsfdb_test_file_io_handle_is_open,
	         (int (*)(intptr_t *, size64_t *, libcerror_error_t **)) &nsfdb_test_file_io_handle_get_size,
	         LIBBFIO_FLAG_IO_HANDLE_NON_MANAGED,
	         error ) );
}

/* Opens the test file data, reads all notes and closes the file
 * Returns the number of notes of which the values could be read -1 if the file could not be opened
 * or -2 on other error
 */
int nsfdb_test_file_read_data(
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error )
{
	libnsfdb_file_t *file = NULL;
	libnsfdb_note_t *note = NULL;
	int error_result      = -1;
	int note_index        = 0;
	int number_of_notes   = 0;
	int number_of_values  = 0;
	int result            = 0;

	if( libnsfdb_file_initialize(
	     &file,
	     error ) != 1 )
	{
		return( -2 );
	}
	if( libnsfdb_file_open_file_io_handle(
	     file,
	     file_io_handle,
	     LIBNSFDB_OPEN_READ,
	     error ) != 1 )
	{
		goto on_error;
	}
	error_result = -2;

	if( libnsfdb_file_get_number_of_notes(
	     file,
	     LIBNSFDB_NOTE_TYPE_ALL,
	     &number_of_notes,
	     error ) != 1 )
	{
		goto on_error;
	}
	for( note_index = 0;
	     note_index < number_of_notes;
	     note_index++ )
	{
		if( libnsfdb_file_get_note(
		     file,
		     LIBNSFDB_NOTE_TYPE_ALL,
		     note_index,
		     &note,
		     error ) != 1 )
		{
			goto on_error;
		}
		if( ( libnsfdb_note_get_number_of_values(
		       note,
		       &number_of_values,
		       error ) == 1 )
		 && ( number_of_values == 2 ) )
		{
			result++;
		}
		else if( ( error != NULL )
		      && ( *error != NULL ) )
		{
			libcerror_error_free(
			 error );
		}
		if( libnsfdb_note_free(
		     &note,
		     error ) != 1 )
		{
			goto on_error;
		}
	}
	if( libnsfdb_file_close(
	     file,
	     error ) != 0 )
	{
		goto on_error;
	}
	if( libnsfdb_file_free(
	     &file,
	     error ) != 1 )
	{
		goto on_error;
	}
	return( result );

on_error:
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( error_result );
}

/* Creates and opens a source file
 * Returns 1 if successful or -1 on error
 */
int nsfdb_test_file_open_source(
     libnsfdb_file_t **file,
     const system_character_t *source,
     libcerror_error_t **error )
{
	static char *function = "nsfdb_test_file_open_source";
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( source == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid source.",
		 function );

		return( -1 );
	}
	if( libnsfdb_file_initialize(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize file.",
		 function );

		goto on_error;
	}
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libnsfdb_file_open_wide(
	          *file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          error );
#else
	result = libnsfdb_file_open(
	          *file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          error );
#endif
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file != NULL )
	{
		libnsfdb_file_free(
		 file,
		 NULL );
	}
	return( -1 );
}

/* Closes and frees a source file
 * Returns 1 if successful or -1 on error
 */
int nsfdb_test_file_close_source(
     libnsfdb_file_t **file,
     libcerror_error_t **error )
{
	static char *function = "nsfdb_test_file_close_source";
	int result            = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libnsfdb_file_close(
	     *file,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close file.",
		 function );

		result = -1;
	}
	if( libnsfdb_file_free(
	     file,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free file.",
		 function );

		result = -1;
	}
	return( result );
}

/* Tests the libnsfdb_file_initialize function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libnsfdb_file_t *file           = NULL;
	int result                      = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	int number_of_malloc_fail_tests = 4;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libnsfdb_file_initialize(
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	file = (libnsfdb_file_t *) 0x12345678UL;

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	file = NULL;

#if defined( HAVE_NSFDB_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libnsfdb_file_initialize with malloc failing
		 */
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_file_initialize(
		          &file,
		          &error );

		if( nsfdb_test_malloc_attempts_before_fail != -1 )
		{
			nsfdb_test_malloc_attempts_before_fail = -1;

			if( file != NULL )
			{
				libnsfdb_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libnsfdb_file_initialize with memset failing
		 */
		nsfdb_test_memset_attempts_before_fail = test_number;

		result = libnsfdb_file_initialize(
		          &file,
		          &error );

		if( nsfdb_test_memset_attempts_before_fail != -1 )
		{
			nsfdb_test_memset_attempts_before_fail = -1;

			if( file != NULL )
			{
				libnsfdb_file_free(
				 &file,
				 NULL );
			}
		}
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "file",
			 file );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_free function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_free(
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_open function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open(
     const system_character_t *source )
{
	char narrow_source[ 256 ];

	libcerror_error_t *error = NULL;
	libnsfdb_file_t *file    = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = nsfdb_test_get_narrow_source(
	          source,
	          narrow_source,
	          256,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open
	 */
	result = libnsfdb_file_open(
	          file,
	          narrow_source,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libnsfdb_file_open(
	          file,
	          narrow_source,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Tests the libnsfdb_file_open_wide function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_wide(
     const system_character_t *source )
{
	wchar_t wide_source[ 256 ];

	libcerror_error_t *error = NULL;
	libnsfdb_file_t *file    = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = nsfdb_test_get_wide_source(
	          source,
	          wide_source,
	          256,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open
	 */
	result = libnsfdb_file_open_wide(
	          file,
	          wide_source,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libnsfdb_file_open_wide(
	          file,
	          wide_source,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Tests the libnsfdb_file_close function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_close(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_close(
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_open and libnsfdb_file_close functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_close(
     const system_character_t *source )
{
	libcerror_error_t *error = NULL;
	libnsfdb_file_t *file    = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libnsfdb_file_open_wide(
	          file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          &error );
#else
	result = libnsfdb_file_open(
	          file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          &error );
#endif

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_close(
	          file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test open and close a second time to validate clean up on close
	 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libnsfdb_file_open_wide(
	          file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          &error );
#else
	result = libnsfdb_file_open(
	          file,
	          source,
	          LIBNSFDB_OPEN_READ,
	          &error );
#endif

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_close(
	          file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_signal_abort function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_signal_abort(
     libnsfdb_file_t *file )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libnsfdb_file_signal_abort(
	          file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libnsfdb_file_signal_abort(
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_get_number_of_notes function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_get_number_of_notes(
      libnsfdb_file_t *file )
{
	libcerror_error_t *error = NULL;
	uint8_t note_type        = 0;
	int number_of_notes      = 0;
	int result               = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_get_number_of_notes(
	          NULL,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test an unsupported note type
	 */
	result = libnsfdb_file_get_number_of_notes(
	          file,
	          (uint8_t) 'z',
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a NULL number of notes value
	 */
	result = libnsfdb_file_get_number_of_notes(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test regular cases
	 */
	note_type = LIBNSFDB_NOTE_TYPE_ALL;

	result = libnsfdb_file_get_number_of_notes(
	          file,
	          note_type,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	NSFDB_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_notes",
	 (int) number_of_notes,
	 -1 );

	note_type = LIBNSFDB_NOTE_TYPE_DATA;

	result = libnsfdb_file_get_number_of_notes(
	          file,
	          note_type,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	note_type = LIBNSFDB_NOTE_TYPE_NON_DATA;

	result = libnsfdb_file_get_number_of_notes(
	          file,
	          note_type,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_get_note function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_get_note(
      libnsfdb_file_t *file )
{
	libnsfdb_note_t *note    = NULL;
	libcerror_error_t *error = NULL;
	int number_of_notes      = 0;
	int note_index           = 0;
	int number_of_values     = 0;
	int result               = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_get_note(
	          NULL,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_get_note(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	note = (libnsfdb_note_t *) 0x12345678UL;

	result = libnsfdb_file_get_note(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0,
	          &note,
	          &error );

	note = NULL;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test a negative note index
	 */
	result = libnsfdb_file_get_note(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          -1,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test regular cases
	 */
	result = libnsfdb_file_get_number_of_notes(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( note_index = 0;
	     note_index < number_of_notes;
	     note_index++ )
	{
		note = NULL;

		result = libnsfdb_file_get_note(
		          file,
		          LIBNSFDB_NOTE_TYPE_ALL,
		          note_index,
		          &note,
		          &error );

		if( result == 1 )
		{
			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "note",
			 note );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libnsfdb_note_get_number_of_values(
			          note,
			          &number_of_values,
			          &error );

			if( result != 1 )
			{
				if( error != NULL )
				{
					libcerror_error_free(
					 &error );
				}
			}
			result = libnsfdb_note_free(
			          &note,
			          &error );

			if( result != 1 )
			{
				if( error != NULL )
				{
					libcerror_error_free(
					 &error );
				}
			}
			NSFDB_TEST_ASSERT_IS_NULL(
			 "note",
			 note );
		}
		else if( result == -1 )
		{
			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
		}
	}
	/* Test an out of bounds note index
	 */
	if( number_of_notes > 0 )
	{
		note = NULL;

		result = libnsfdb_file_get_note(
		          file,
		          LIBNSFDB_NOTE_TYPE_ALL,
		          number_of_notes,
		          &note,
		          &error );

		if( result == -1 )
		{
			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
		}
		if( note != NULL )
		{
			libnsfdb_note_free(
			 &note,
			 NULL );
		}
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_get_note_by_identifier function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_get_note_by_identifier(
      libnsfdb_file_t *file )
{
	libnsfdb_note_t *note    = NULL;
	libcerror_error_t *error = NULL;
	uint32_t note_identifier = 0;
	int note_type            = 0;
	int note_type_index      = 0;
	int result               = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_get_note_by_identifier(
	          NULL,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0x00000000,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_get_note_by_identifier(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0x00000000,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	note = (libnsfdb_note_t *) 0x12345678UL;

	result = libnsfdb_file_get_note_by_identifier(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0x00000000,
	          &note,
	          &error );

	note = NULL;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test regular cases
	 * The result depends on the note identifiers present in the file
	 * the invariant is that a successful result returns a note and an
	 * error result sets an error
	 */
	for( note_type_index = 0;
	     note_type_index < 3;
	     note_type_index++ )
	{
		if( note_type_index == 0 )
		{
			note_type = LIBNSFDB_NOTE_TYPE_ALL;
		}
		else if( note_type_index == 1 )
		{
			note_type = LIBNSFDB_NOTE_TYPE_DATA;
		}
		else
		{
			note_type = LIBNSFDB_NOTE_TYPE_NON_DATA;
		}
		for( note_identifier = 0;
		     note_identifier < 8;
		     note_identifier++ )
		{
			note = NULL;

			result = libnsfdb_file_get_note_by_identifier(
			          file,
			          note_type,
			          note_identifier,
			          &note,
			          &error );

			if( result == 1 )
			{
				NSFDB_TEST_ASSERT_IS_NOT_NULL(
				 "note",
				 note );

				NSFDB_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libnsfdb_note_free(
				          &note,
				          &error );

				if( result != 1 )
				{
					if( error != NULL )
					{
						libcerror_error_free(
						 &error );
					}
				}
				NSFDB_TEST_ASSERT_IS_NULL(
				 "note",
				 note );
			}
			else if( result == -1 )
			{
				if( error != NULL )
				{
					libcerror_error_free(
					 &error );
				}
			}
			else
			{
				NSFDB_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				if( error != NULL )
				{
					libcerror_error_free(
					 &error );
				}
			}
		}
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	return( 0 );
}

/* Tests the libnsfdb_file_open_file_io_handle function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_file_io_handle(
     const system_character_t *source )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libnsfdb_file_t *file            = NULL;
	size_t source_length             = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_file_initialize(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	source_length = system_string_length(
	                 source );

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	result = libbfio_file_set_name_wide(
	          file_io_handle,
	          source,
	          source_length,
	          &error );
#else
	result = libbfio_file_set_name(
	          file_io_handle,
	          source,
	          source_length,
	          &error );
#endif

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libnsfdb_file_open_file_io_handle(
	          NULL,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          NULL,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          0,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_ACCESS_FLAG_WRITE,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test regular open and duplicate open error
	 */
	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libnsfdb_file_close(
	          file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

/* Tests the libnsfdb_file_open_read function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_read(
     libnsfdb_file_t *file )
{
	libcerror_error_t *error                = NULL;
	libnsfdb_internal_file_t *internal_file = NULL;
	libnsfdb_io_handle_t *saved_io_handle   = NULL;
	libfdata_list_t *saved_summary_list     = NULL;
	libfcache_cache_t *saved_summary_cache  = NULL;
	libfdata_list_t *saved_non_summary_list = NULL;
	int result                              = 0;

	/* Test error cases
	 */
	result = libnsfdb_file_open_read(
	          NULL,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	internal_file = (libnsfdb_internal_file_t *) file;

	/* Test summary bucket list already set
	 */
	result = libnsfdb_file_open_read(
	          internal_file,
	          internal_file->file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Test summary bucket cache already set
	 */
	saved_summary_list                 = internal_file->summary_bucket_list;
	internal_file->summary_bucket_list = NULL;

	result = libnsfdb_file_open_read(
	          internal_file,
	          internal_file->file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Test non-summary bucket list already set
	 */
	saved_summary_cache                 = internal_file->summary_bucket_cache;
	internal_file->summary_bucket_cache = NULL;

	result = libnsfdb_file_open_read(
	          internal_file,
	          internal_file->file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Test non-summary bucket cache already set
	 */
	saved_non_summary_list                 = internal_file->non_summary_bucket_list;
	internal_file->non_summary_bucket_list = NULL;

	result = libnsfdb_file_open_read(
	          internal_file,
	          internal_file->file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Test missing IO handle
	 */
	saved_io_handle          = internal_file->io_handle;
	internal_file->io_handle = NULL;

	result = libnsfdb_file_open_read(
	          internal_file,
	          internal_file->file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Restore internal fields
	 */
	internal_file->io_handle               = saved_io_handle;
	internal_file->non_summary_bucket_list = saved_non_summary_list;
	internal_file->summary_bucket_cache    = saved_summary_cache;
	internal_file->summary_bucket_list     = saved_summary_list;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( internal_file != NULL )
	{
		if( saved_io_handle != NULL )
		{
			internal_file->io_handle = saved_io_handle;
		}
		if( saved_non_summary_list != NULL )
		{
			internal_file->non_summary_bucket_list = saved_non_summary_list;
		}
		if( saved_summary_cache != NULL )
		{
			internal_file->summary_bucket_cache = saved_summary_cache;
		}
		if( saved_summary_list != NULL )
		{
			internal_file->summary_bucket_list = saved_summary_list;
		}
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

/* Tests reading a synthetic file
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_read_synthetic(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )
	uint8_t expected_value_data[ 4 ]  = { 0x01, 0x02, 0x03, 0x04 };
	libnsfdb_note_value_t *note_value = NULL;
#endif

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libnsfdb_file_t *file            = NULL;
	libnsfdb_note_t *note            = NULL;
	size_t data_size                 = 0;
	int number_of_notes              = 0;
	int number_of_values             = 0;
	int result                       = 0;

	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libnsfdb_file_get_number_of_notes(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "number_of_notes",
	 number_of_notes,
	 2 );

	result = libnsfdb_file_get_note(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_note_get_number_of_values(
	          note,
	          &number_of_values,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "number_of_values",
	 number_of_values,
	 2 );

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

	/* The first item has a summary value of 4 bytes, the second item has no data
	 */
	NSFDB_TEST_ASSERT_EQUAL_UINT16(
	 "note_class",
	 ( (libnsfdb_internal_note_t *) note )->note_class,
	 1 );

	result = libcdata_array_get_entry_by_index(
	          ( (libnsfdb_internal_note_t *) note )->values,
	          0,
	          (intptr_t **) &note_value,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_UINT16(
	 "note_value->data_size",
	 note_value->data_size,
	 4 );

	result = memory_compare(
	          note_value->data,
	          expected_value_data,
	          4 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libcdata_array_get_entry_by_index(
	          ( (libnsfdb_internal_note_t *) note )->values,
	          1,
	          (intptr_t **) &note_value,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "note_value->data",
	 note_value->data );

#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

	result = libnsfdb_note_free(
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test retrieving notes by identifier and note type
	 */
	result = libnsfdb_file_get_note_by_identifier(
	          file,
	          LIBNSFDB_NOTE_TYPE_NON_DATA,
	          0x00000200UL,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "note",
	 note );

	result = libnsfdb_note_free(
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_get_note_by_identifier(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0x00000104UL,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "note",
	 note );

	result = libnsfdb_file_get_number_of_notes(
	          file,
	          LIBNSFDB_NOTE_TYPE_DATA,
	          &number_of_notes,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "number_of_notes",
	 number_of_notes,
	 1 );

	result = libnsfdb_file_close(
	          file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#define NSFDB_TEST_FILE_NOTE_OFFSET			( NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET + 66 )

#define NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( member ) \
	( NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + offsetof( nsfdb_superblock_header_t, member ) )

#define NSFDB_TEST_FILE_BDB_MEMBER( member ) \
	( NSFDB_TEST_FILE_BDB_OFFSET + offsetof( nsfdb_bucket_descriptor_block_header_t, member ) )

#define NSFDB_TEST_FILE_NOTE_MEMBER( member ) \
	( NSFDB_TEST_FILE_NOTE_OFFSET + offsetof( nsfdb_note_header_t, member ) )

typedef struct nsfdb_test_file_corruption nsfdb_test_file_corruption_t;

struct nsfdb_test_file_corruption
{
	size_t offset;
	uint8_t size;
	uint32_t value;

	/* The number of notes of which the values can be read or -1 if the file cannot be opened
	 */
	int expected_result;
};

/* Writes a little-endian value of 1, 2 or 4 bytes into the test file data
 */
void nsfdb_test_file_set_value(
      size_t offset,
      uint8_t size,
      uint32_t value )
{
	uint8_t byte_index = 0;

	for( byte_index = 0;
	     byte_index < size;
	     byte_index++ )
	{
		nsfdb_test_file_data[ offset + byte_index ] = (uint8_t) ( value >> ( 8 * byte_index ) );
	}
}

/* Updates the checksum in the footer of the superblock or bucket descriptor block
 */
void nsfdb_test_file_set_data_checksum(
      size_t block_offset,
      size_t header_size,
      size_t size_member_offset )
{
	uint32_t block_size = 0;
	uint32_t checksum   = 0;

	byte_stream_copy_to_uint32_little_endian(
	 &( nsfdb_test_file_data[ block_offset + size_member_offset ] ),
	 block_size );

	/* The footer consists of 8 bytes modification time and 4 bytes checksum
	 */
	checksum = nsfdb_test_file_checksum(
	            &( nsfdb_test_file_data[ block_offset + header_size ] ),
	            (size_t) block_size - header_size - 12,
	            0 );

	nsfdb_test_file_set_value(
	 block_offset + block_size - 4,
	 4,
	 checksum );
}

/* Reads the test file data
 * Returns the number of notes of which the values could be read -1 if the file could not be opened
 * or -2 on other error
 */
int nsfdb_test_file_read_data_of_size(
     size_t data_size )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	int result                       = 0;

	if( nsfdb_test_file_io_handle_initialize(
	     &file_io_handle,
	     &test_io_handle,
	     data_size,
	     &error ) != 1 )
	{
		return( -2 );
	}
	result = nsfdb_test_file_read_data(
	          file_io_handle,
	          &error );

	if( ( result == -1 )
	 && ( error == NULL ) )
	{
		result = -2;
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( libbfio_handle_free(
	     &file_io_handle,
	     NULL ) != 1 )
	{
		return( -2 );
	}
	return( result );
}

/* Tests reading a synthetic file with corrupted values
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_read_corrupted(
     void )
{
	nsfdb_test_file_corruption_t corruptions[ ] = {
		/* Values that prevent the file from being opened
		 */
		{ 0, 1, 0x1b, -1 },
		{ 6 + offsetof( nsfdb_database_information_t, file_size ), 4, 0, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( signature ), 2, 0x000f, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( size ), 4, 16, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( size ), 4, 0x01000000UL, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( compression_type ), 2, 2, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( uncompressed_size ), 4, 0x04000001UL, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( uncompressed_size ), 4, 64, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_summary_bucket_descriptor_pages ), 4, 2, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_non_summary_bucket_descriptor_pages ), 4, 2, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( rrv_bucket_size ), 4, 0, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( bitmap_size ), 4, 0, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( data_note_identifier_table_size ), 4, 0, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( modified_note_log_size ), 4, 0, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( folder_directory_object_size ), 4, 0, -1 },
		/* 571 summary bucket descriptors of 14 bytes exceed the page of 7982 bytes
		 */
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_summary_buckets ), 4, 571, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_summary_buckets ), 4, 2000, -1 },
		/* 1355 non-summary bucket descriptors of 6 bytes exceed the page of 8128 bytes
		 */
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_non_summary_buckets ), 4, 1355, -1 },
		{ NSFDB_TEST_FILE_SUPERBLOCK_MEMBER( number_of_non_summary_buckets ), 4, 2000, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( signature ), 2, 0x0002, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( version ), 2, 0x0003, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( compression_type ), 2, 2, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( uncompressed_size ), 4, 0x04000001UL, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( size ), 4, 16, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( size ), 4, 257, -1 },
		{ NSFDB_TEST_FILE_BDB_MEMBER( number_of_unique_name_keys ), 4, 100, -1 },
		/* Values that prevent the values of the notes from being read
		 */
		{ NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET, 1, 0x03, 0 },
		{ NSFDB_TEST_FILE_NON_SUMMARY_BUCKET_OFFSET, 1, 0x03, 0 },
		/* RRV entries with a summary bucket index of 2 and a slot index of 0 and 2
		 */
		{ NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET + 32, 4, 0x80000002UL, 1 },
		{ NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET + 36, 4, 0, 1 },
		{ NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET + 36, 4, 2, 1 },
		/* The size of the summary bucket slot is smaller than the note header
		 */
		{ NSFDB_TEST_FILE_SUMMARY_BUCKET_OFFSET + 254, 2, 16, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( signature ), 2, 0x0005, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( size ), 4, 16, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( number_of_note_items ), 2, 100, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( non_summary_data_identifier ), 4, 0x00000001UL, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( non_summary_data_identifier ), 4, 0x81000002UL, 0 },
		{ NSFDB_TEST_FILE_NOTE_MEMBER( non_summary_data_identifier ), 4, 0x82000001UL, 0 },
		/* The UNK table index and data size of the first note item
		 */
		{ NSFDB_TEST_FILE_NOTE_OFFSET + sizeof( nsfdb_note_header_t ), 2, 2, 0 },
		{ NSFDB_TEST_FILE_NOTE_OFFSET + sizeof( nsfdb_note_header_t ) + 4, 2, 5, 0 } };

	size_t corruption_index = 0;
	size_t data_size        = 0;
	int result              = 0;

	/* Test the uncorrupted data
	 */
	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 2 );

	for( corruption_index = 0;
	     corruption_index < ( sizeof( corruptions ) / sizeof( nsfdb_test_file_corruption_t ) );
	     corruption_index++ )
	{
		data_size = nsfdb_test_file_build();

		nsfdb_test_file_set_value(
		 corruptions[ corruption_index ].offset,
		 corruptions[ corruption_index ].size,
		 corruptions[ corruption_index ].value );

		/* Keep the checksum of the bucket descriptor block header valid
		 */
		nsfdb_test_file_set_bdb_header_checksum();

		result = nsfdb_test_file_read_data_of_size(
		          data_size );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 corruptions[ corruption_index ].expected_result );
	}
	/* Test RRV bucket descriptors that exceed the data of the bucket descriptor block,
	 * without unique name keys so that no other check fails
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_set_value(
	 NSFDB_TEST_FILE_BDB_MEMBER( number_of_unique_name_keys ),
	 4,
	 0 );

	nsfdb_test_file_set_value(
	 NSFDB_TEST_FILE_BDB_MEMBER( number_of_rrv_bucket_descriptors ),
	 4,
	 6 );

	nsfdb_test_file_set_bdb_header_checksum();

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Test a mismatch in the checksum of the bucket descriptor block header
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_MEMBER( write_count ) ] ^= 0xff;

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Test a mismatch in the checksum of the bucket descriptor block data
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET + sizeof( nsfdb_bucket_descriptor_block_header_t ) ] ^= 0xff;

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Test a mismatch in the checksum of the superblock data
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + sizeof( nsfdb_superblock_header_t ) ] ^= 0xff;

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Test unsupported compressed data in the bucket descriptor block
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET + sizeof( nsfdb_bucket_descriptor_block_header_t ) + 4 ] = 0;

	nsfdb_test_file_set_data_checksum(
	 NSFDB_TEST_FILE_BDB_OFFSET,
	 sizeof( nsfdb_bucket_descriptor_block_header_t ),
	 offsetof( nsfdb_bucket_descriptor_block_header_t, size ) );

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	/* Test unsupported compressed data in the superblock
	 */
	data_size = nsfdb_test_file_build();

	nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + sizeof( nsfdb_superblock_header_t ) + 4 ] = 0;

	nsfdb_test_file_set_data_checksum(
	 NSFDB_TEST_FILE_SUPERBLOCK_OFFSET,
	 sizeof( nsfdb_superblock_header_t ),
	 offsetof( nsfdb_superblock_header_t, size ) );

	result = nsfdb_test_file_read_data_of_size(
	          data_size );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests reading a synthetic file with failing file IO
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_read_io_errors(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libnsfdb_file_t *file            = NULL;
	size_t data_size                 = 0;
	size_t truncated_size            = 0;
	int result                       = 0;
	int test_number                  = 0;

	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test with a read and get size failing
	 */
	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		test_io_handle.number_of_reads_before_fail = test_number;
		test_io_handle.has_failed = 0;

		result = nsfdb_test_file_read_data(
		          file_io_handle,
		          &error );

		if( test_io_handle.has_failed == 0 )
		{
			break;
		}
		NSFDB_TEST_ASSERT_LESS_THAN_INT(
		 "result",
		 result,
		 2 );

		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
	}
	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 2 );

	test_io_handle.number_of_reads_before_fail = -1;

	/* The size is cached by the file IO handle, therefore a new file IO handle is used
	 */
	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	test_io_handle.number_of_get_size_before_fail = 0;

	result = nsfdb_test_file_read_data(
	          file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "test_io_handle.has_failed",
	 test_io_handle.has_failed,
	 1 );

	test_io_handle.number_of_get_size_before_fail = -1;

	/* Test with open, is open and close failing
	 */
	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	test_io_handle.fail_open = 1;

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	test_io_handle.fail_open = 0;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	test_io_handle.fail_is_open = 1;

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	test_io_handle.fail_is_open = 0;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	test_io_handle.fail_close = 1;

	result = libnsfdb_file_close(
	          file,
	          &error );

	test_io_handle.fail_close = 0;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test libnsfdb_check_file_signature_file_io_handle with is open and close failing
	 */
	test_io_handle.fail_is_open = 1;

	result = libnsfdb_check_file_signature_file_io_handle(
	          file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	test_io_handle.fail_is_open = 0;
	test_io_handle.fail_close   = 1;
	test_io_handle.is_open      = 0;

	result = libnsfdb_check_file_signature_file_io_handle(
	          file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	test_io_handle.fail_close = 0;
	test_io_handle.is_open    = 0;

	/* Test freeing a file that cannot be closed
	 */
	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	test_io_handle.fail_close = 1;

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	test_io_handle.fail_close = 0;
	test_io_handle.is_open    = 0;

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test with truncated data
	 */
	for( truncated_size = 0;
	     truncated_size < data_size;
	     truncated_size += ( truncated_size < NSFDB_TEST_FILE_SUPERBLOCK_OFFSET + 128 ) ? 16 : 1024 )
	{
		result = nsfdb_test_file_read_data_of_size(
		          truncated_size );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );
	}
	for( truncated_size = data_size - 16;
	     truncated_size < data_size;
	     truncated_size++ )
	{
		result = nsfdb_test_file_read_data_of_size(
		          truncated_size );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests reading a synthetic file with failing memory functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_read_memory_errors(
     void )
{
	int *attempts_before_fail[ 4 ] = {
		&nsfdb_test_malloc_attempts_before_fail,
		&nsfdb_test_memcpy_attempts_before_fail,
		&nsfdb_test_memset_attempts_before_fail,
		&nsfdb_test_realloc_attempts_before_fail };

	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	size_t data_size                 = 0;
	int function_index               = 0;
	int has_failed                   = 0;
	int result                       = 0;
	int test_number                  = 0;

	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( function_index = 0;
	     function_index < 4;
	     function_index++ )
	{
		for( test_number = 0;
		     test_number < 2000;
		     test_number++ )
		{
			*( attempts_before_fail[ function_index ] ) = test_number;

			result = nsfdb_test_file_read_data(
			          file_io_handle,
			          &error );

			has_failed = ( *( attempts_before_fail[ function_index ] ) == -1 );

			*( attempts_before_fail[ function_index ] ) = -1;

			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
			if( has_failed == 0 )
			{
				break;
			}
			NSFDB_TEST_ASSERT_LESS_THAN_INT(
			 "result",
			 result,
			 2 );
		}
		/* Without a failing function all notes can be read
		 */
		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 2 );
	}
	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

/* Tests the error cases of the libnsfdb_file_open and libnsfdb_file_open_wide functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_errors(
     void )
{
	const char *missing_filename  = "nsfdb_test_file_missing_source.nsf";
	libcerror_error_t *error      = NULL;
	libnsfdb_file_t *file         = NULL;
	int result                    = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	int test_number               = 0;
#endif

	/* Initialize test
	 */
	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases of libnsfdb_file_open
	 */
	result = libnsfdb_file_open(
	          NULL,
	          missing_filename,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open(
	          file,
	          NULL,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open(
	          file,
	          missing_filename,
	          0,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open(
	          file,
	          missing_filename,
	          LIBNSFDB_ACCESS_FLAG_WRITE,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open(
	          file,
	          missing_filename,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

	/* Test error cases of libnsfdb_file_open_wide
	 */
	result = libnsfdb_file_open_wide(
	          NULL,
	          L"nsfdb_test_file_missing_source.nsf",
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_wide(
	          file,
	          NULL,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_wide(
	          file,
	          L"nsfdb_test_file_missing_source.nsf",
	          0,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_wide(
	          file,
	          L"nsfdb_test_file_missing_source.nsf",
	          LIBNSFDB_ACCESS_FLAG_WRITE,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_open_wide(
	          file,
	          L"nsfdb_test_file_missing_source.nsf",
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

#if defined( HAVE_NSFDB_TEST_MEMORY )

	/* Test libnsfdb_file_open and libnsfdb_file_open_wide with malloc failing
	 */
	for( test_number = 0;
	     test_number < 8;
	     test_number++ )
	{
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_file_open(
		          file,
		          missing_filename,
		          LIBNSFDB_OPEN_READ,
		          &error );

		nsfdb_test_malloc_attempts_before_fail = -1;

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
#if defined( HAVE_WIDE_CHARACTER_TYPE )

		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_file_open_wide(
		          file,
		          L"nsfdb_test_file_missing_source.nsf",
		          LIBNSFDB_OPEN_READ,
		          &error );

		nsfdb_test_malloc_attempts_before_fail = -1;

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */
	}
	/* Test libnsfdb_check_file_signature with malloc failing
	 */
	for( test_number = 0;
	     test_number < 8;
	     test_number++ )
	{
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_check_file_signature(
		          missing_filename,
		          &error );

		nsfdb_test_malloc_attempts_before_fail = -1;

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
#if defined( HAVE_WIDE_CHARACTER_TYPE )

		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_check_file_signature_wide(
		          L"nsfdb_test_file_missing_source.nsf",
		          &error );

		nsfdb_test_malloc_attempts_before_fail = -1;

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */
	}
#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests retrieving and cloning notes of a synthetic file with malloc failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_get_note_memory_errors(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libnsfdb_file_t *file            = NULL;
	libnsfdb_note_t *note            = NULL;
	libnsfdb_note_t *note_clone      = NULL;
	size_t data_size                 = 0;
	int has_failed                   = 0;
	int result                       = 0;
	int test_number                  = 0;

	/* Initialize test
	 */
	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the RRV buckets so that they are cached
	 */
	result = libnsfdb_file_get_note_by_identifier(
	          file,
	          LIBNSFDB_NOTE_TYPE_ALL,
	          0x00000100UL,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_note_free(
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_number = 0;
	     test_number < 16;
	     test_number++ )
	{
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_file_get_note_by_identifier(
		          file,
		          LIBNSFDB_NOTE_TYPE_ALL,
		          0x00000100UL,
		          &note,
		          &error );

		has_failed = ( nsfdb_test_malloc_attempts_before_fail == -1 );

		nsfdb_test_malloc_attempts_before_fail = -1;

		if( has_failed == 0 )
		{
			break;
		}
		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "note",
		 note );

		libcerror_error_free(
		 &error );
	}
	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

	for( test_number = 0;
	     test_number < 16;
	     test_number++ )
	{
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = libnsfdb_note_clone(
		          &note_clone,
		          note,
		          &error );

		has_failed = ( nsfdb_test_malloc_attempts_before_fail == -1 );

		nsfdb_test_malloc_attempts_before_fail = -1;

		if( has_failed == 0 )
		{
			break;
		}
		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "note_clone",
		 note_clone );

		libcerror_error_free(
		 &error );
	}
	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_note_free(
	          &note_clone,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

	/* Clean up
	 */
	result = libnsfdb_note_free(
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( note_clone != NULL )
	{
		libnsfdb_note_free(
		 &note_clone,
		 NULL );
	}
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests opening a synthetic file with more buckets than fit in the initial
 * allocation of the lists and arrays, with realloc failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_open_many_buckets_memory_errors(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle                   = NULL;
	libcerror_error_t *error                           = NULL;
	libnsfdb_file_t *file                              = NULL;
	nsfdb_database_information2_t *information2        = NULL;
	nsfdb_superblock_header_t *superblock_header       = NULL;
	nsfdb_bucket_descriptor_block_header_t *bdb_header = NULL;
	size_t data_size                                   = 0;
	int descriptor_index                               = 0;
	int has_failed                                     = 0;
	int number_of_notes                                = 0;
	int result                                         = 0;
	int test_number                                    = 0;

	/* Initialize test with 40 RRV bucket descriptors and no unique name keys
	 */
	data_size = nsfdb_test_file_build();

	for( descriptor_index = 0;
	     descriptor_index < 40;
	     descriptor_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 &( nsfdb_test_file_bdb_data[ descriptor_index * 8 ] ),
		 (uint32_t) ( NSFDB_TEST_FILE_DATA_RRV_BUCKET_OFFSET >> 8 ) );

		byte_stream_copy_from_uint32_little_endian(
		 &( nsfdb_test_file_bdb_data[ ( descriptor_index * 8 ) + 4 ] ),
		 (uint32_t) ( descriptor_index + 1 ) * 0x00000100UL );
	}
	bdb_header = (nsfdb_bucket_descriptor_block_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_BDB_OFFSET ] );

	byte_stream_copy_from_uint32_little_endian(
	 bdb_header->number_of_unique_name_keys,
	 (uint32_t) 0 );

	byte_stream_copy_from_uint32_little_endian(
	 bdb_header->number_of_rrv_bucket_descriptors,
	 (uint32_t) 40 );

	/* The bucket descriptor block overwrites the summary bucket, which is not read on open
	 */
	nsfdb_test_file_build_bdb(
	 40 * 8 );

	information2 = (nsfdb_database_information2_t *) &( nsfdb_test_file_data[ 6
	                + sizeof( nsfdb_database_information_t )
	                + sizeof( nsfdb_database_replication_information_t )
	                + sizeof( nsfdb_database_header_t ) ] );

	byte_stream_copy_from_uint32_little_endian(
	 information2->bucket_descriptor_block1_size,
	 (uint32_t) 512 );

	superblock_header = (nsfdb_superblock_header_t *) &( nsfdb_test_file_data[ NSFDB_TEST_FILE_SUPERBLOCK_OFFSET ] );

	byte_stream_copy_from_uint32_little_endian(
	 superblock_header->number_of_summary_buckets,
	 (uint32_t) 40 );

	byte_stream_copy_from_uint32_little_endian(
	 superblock_header->number_of_non_summary_buckets,
	 (uint32_t) 40 );

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		result = libnsfdb_file_initialize(
		          &file,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		nsfdb_test_realloc_attempts_before_fail = test_number;

		result = libnsfdb_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBNSFDB_OPEN_READ,
		          &error );

		has_failed = ( nsfdb_test_realloc_attempts_before_fail == -1 );

		nsfdb_test_realloc_attempts_before_fail = -1;

		if( has_failed != 0 )
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			libcerror_error_free(
			 &error );
		}
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libnsfdb_file_get_number_of_notes(
			          file,
			          LIBNSFDB_NOTE_TYPE_ALL,
			          &number_of_notes,
			          &error );

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "number_of_notes",
			 number_of_notes,
			 40 );
		}
		result = libnsfdb_file_free(
		          &file,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( has_failed == 0 )
		{
			break;
		}
	}
	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "has_failed",
	 has_failed,
	 0 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

/* Tests reading the values of a note and closing a file with missing internal values
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_missing_internal_values(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle        = NULL;
	libcdata_array_t *saved_table           = NULL;
	libcerror_error_t *error                = NULL;
	libnsfdb_bucket_slot_t *bucket_slot     = NULL;
	libnsfdb_bucket_t *bucket               = NULL;
	libnsfdb_file_t *file                   = NULL;
	libnsfdb_internal_file_t *internal_file = NULL;
	libnsfdb_internal_note_t *internal_note = NULL;
	libnsfdb_note_t *note                   = NULL;
	libnsfdb_rrv_value_t *saved_rrv_value   = NULL;
	uint8_t *saved_data                     = NULL;
	size_t data_size                        = 0;
	int bucket_list_index                   = 0;
	int number_of_values                    = 0;
	int restore_result                      = 0;
	int result                              = 0;

	/* Initialize test
	 */
	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_initialize(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBNSFDB_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_file_get_note(
	          file,
	          LIBNSFDB_NOTE_TYPE_DATA,
	          0,
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	internal_file = (libnsfdb_internal_file_t *) file;
	internal_note = (libnsfdb_internal_note_t *) note;

	/* Test with a missing RRV value
	 */
	saved_rrv_value          = internal_note->rrv_value;
	internal_note->rrv_value = NULL;

	result = libnsfdb_note_get_number_of_values(
	          note,
	          &number_of_values,
	          &error );

	internal_note->rrv_value = saved_rrv_value;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test with missing summary and non-summary bucket slot data and slots
	 */
	for( bucket_list_index = 0;
	     bucket_list_index < 2;
	     bucket_list_index++ )
	{
		result = libnsfdb_bucket_list_get_bucket_by_index(
		          ( bucket_list_index == 0 ) ? internal_note->summary_bucket_list : internal_note->non_summary_bucket_list,
		          file_io_handle,
		          ( bucket_list_index == 0 ) ? internal_note->summary_bucket_cache : internal_note->non_summary_bucket_cache,
		          1,
		          &bucket,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libnsfdb_bucket_get_slot(
		          bucket,
		          1,
		          &bucket_slot,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( bucket_list_index == 0 )
		{
			saved_data        = bucket_slot->data;
			bucket_slot->data = NULL;

			result = libnsfdb_note_get_number_of_values(
			          note,
			          &number_of_values,
			          &error );

			bucket_slot->data = saved_data;

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
		result = libcdata_array_set_entry_by_index(
		          bucket->slots_array,
		          0,
		          NULL,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libnsfdb_note_get_number_of_values(
		          note,
		          &number_of_values,
		          &error );

		restore_result = libcdata_array_set_entry_by_index(
		                  bucket->slots_array,
		                  0,
		                  (intptr_t *) bucket_slot,
		                  NULL );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "restore_result",
		 restore_result,
		 1 );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		NSFDB_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		/* Remove the values so that the next test reads them again
		 */
		if( internal_note->values != NULL )
		{
			result = libcdata_array_free(
			          &( internal_note->values ),
			          (int (*)(intptr_t **, libcerror_error_t **)) &libnsfdb_note_value_free,
			          &error );

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	result = libnsfdb_note_free(
	          &note,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test closing a file with a missing UNK table
	 */
	saved_table                                     = internal_file->io_handle->unique_name_key_table;
	internal_file->io_handle->unique_name_key_table = NULL;

	result = libnsfdb_file_close(
	          file,
	          &error );

	internal_file->io_handle->unique_name_key_table = saved_table;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( note != NULL )
	{
		libnsfdb_note_free(
		 &note,
		 NULL );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libnsfdb_io_handle_read_bucket_descriptor_block function with get size failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_read_bucket_descriptor_block_get_size_error(
     void )
{
	nsfdb_test_file_io_handle_t test_io_handle;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libnsfdb_io_handle_t *io_handle  = NULL;
	size_t data_size                 = 0;
	int result                       = 0;

	/* Initialize test
	 */
	data_size = nsfdb_test_file_build();

	result = nsfdb_test_file_io_handle_initialize(
	          &file_io_handle,
	          &test_io_handle,
	          data_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libnsfdb_io_handle_initialize(
	          &io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	test_io_handle.number_of_get_size_before_fail = 0;

	result = libnsfdb_io_handle_read_bucket_descriptor_block(
	          io_handle,
	          file_io_handle,
	          NSFDB_TEST_FILE_BDB_OFFSET,
	          256,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "test_io_handle.has_failed",
	 test_io_handle.has_failed,
	 1 );

	/* Clean up
	 */
	result = libnsfdb_io_handle_free(
	          &io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( io_handle != NULL )
	{
		libnsfdb_io_handle_free(
		 &io_handle,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests the libnsfdb_file_close function with close failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_file_close_errors(
     const system_character_t *source )
{
	libcerror_error_t *error = NULL;
	libnsfdb_file_t *file    = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = nsfdb_test_file_open_source(
	          &file,
	          source,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test with closing and freeing the file IO handle, that was created by the library, failing
	 */
	nsfdb_test_close_attempts_before_fail = 0;
	nsfdb_test_close_number_of_failures   = 3;

	result = libnsfdb_file_close(
	          file,
	          &error );

	nsfdb_test_close_attempts_before_fail = -1;
	nsfdb_test_close_number_of_failures   = 1;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libnsfdb_file_free(
	          &file,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libnsfdb_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc,
     wchar_t * const argv[] )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
	libcerror_error_t *error   = NULL;
	libnsfdb_file_t *file      = NULL;
	system_character_t *source = NULL;
	system_integer_t option    = 0;
	int result                 = 0;

	while( ( option = nsfdb_test_getopt(
	                   argc,
	                   argv,
	                   _SYSTEM_STRING( "" ) ) ) != (system_integer_t) -1 )
	{
		switch( option )
		{
			case (system_integer_t) '?':
			default:
				fprintf(
				 stderr,
				 "Invalid argument: %" PRIs_SYSTEM ".\n",
				 argv[ optind - 1 ] );

				return( EXIT_FAILURE );
		}
	}
	if( optind < argc )
	{
		source = argv[ optind ];
	}
#if defined( HAVE_DEBUG_OUTPUT ) && defined( NSFDB_TEST_FILE_VERBOSE )
	libnsfdb_notify_set_verbose(
	 1 );
	libnsfdb_notify_set_stream(
	 stderr,
	 NULL );
#endif

	NSFDB_TEST_RUN(
	 "libnsfdb_file_initialize",
	 nsfdb_test_file_initialize );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_free",
	 nsfdb_test_file_free );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_open errors",
	 nsfdb_test_file_open_errors );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_read_synthetic",
	 nsfdb_test_file_read_synthetic );

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

	NSFDB_TEST_RUN(
	 "libnsfdb_file missing internal values",
	 nsfdb_test_file_missing_internal_values );

	NSFDB_TEST_RUN(
	 "libnsfdb_io_handle_read_bucket_descriptor_block get size error",
	 nsfdb_test_file_read_bucket_descriptor_block_get_size_error );

#endif

	NSFDB_TEST_RUN(
	 "libnsfdb_file_read_corrupted",
	 nsfdb_test_file_read_corrupted );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_read_io_errors",
	 nsfdb_test_file_read_io_errors );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	NSFDB_TEST_RUN(
	 "libnsfdb_file_read_memory_errors",
	 nsfdb_test_file_read_memory_errors );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_get_note memory errors",
	 nsfdb_test_file_get_note_memory_errors );

	NSFDB_TEST_RUN(
	 "libnsfdb_file_open many buckets memory errors",
	 nsfdb_test_file_open_many_buckets_memory_errors );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_open",
		 nsfdb_test_file_open,
		 source );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_open_wide",
		 nsfdb_test_file_open_wide,
		 source );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_open_file_io_handle",
		 nsfdb_test_file_open_file_io_handle,
		 source );

		NSFDB_TEST_RUN(
		 "libnsfdb_file_close",
		 nsfdb_test_file_close );

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_open_close",
		 nsfdb_test_file_open_close,
		 source );

#if defined( HAVE_NSFDB_TEST_MEMORY )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_close errors",
		 nsfdb_test_file_close_errors,
		 source );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

		/* Initialize test
		 */
		result = nsfdb_test_file_open_source(
		          &file,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		NSFDB_TEST_ASSERT_IS_NOT_NULL(
		 "file",
		 file );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_signal_abort",
		 nsfdb_test_file_signal_abort,
		 file );

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_open_read",
		 nsfdb_test_file_open_read,
		 file );

#endif

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_get_number_of_notes",
		 nsfdb_test_file_get_number_of_notes,
		 file );

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_get_note",
		 nsfdb_test_file_get_note,
		 file );

		NSFDB_TEST_RUN_WITH_ARGS(
		 "libnsfdb_file_get_note_by_identifier",
		 nsfdb_test_file_get_note_by_identifier,
		 file );

		/* Clean up
		 */
		result = nsfdb_test_file_close_source(
		          &file,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		NSFDB_TEST_ASSERT_IS_NULL(
	         "file",
	         file );

	        NSFDB_TEST_ASSERT_IS_NULL(
	         "error",
	         error );
	}
#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		nsfdb_test_file_close_source(
		 &file,
		 NULL );
	}
	return( EXIT_FAILURE );
}

