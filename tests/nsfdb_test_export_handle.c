/*
 * Export handle test program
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
#include <memory.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "nsfdb_test_getopt.h"
#include "nsfdb_test_libcerror.h"
#include "nsfdb_test_libcnotify.h"
#include "nsfdb_test_libnsfdb.h"
#include "nsfdb_test_macros.h"
#include "nsfdb_test_memory.h"
#include "nsfdb_test_unused.h"

#include "../nsfdbtools/export_handle.h"
#include "../nsfdbtools/log_handle.h"

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )
#include "../libnsfdb/libnsfdb_file.h"
#include "../libnsfdb/libnsfdb_io_handle.h"
#include "../libnsfdb/libnsfdb_libcdata.h"
#include "../libnsfdb/libnsfdb_note.h"
#include "../libnsfdb/libnsfdb_unique_name_key.h"
#endif

/* Removes a test directory
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_remove_directory(
     const system_character_t *directory_name )
{
#if defined( WINAPI )
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( RemoveDirectoryW(
	     (LPCWSTR) directory_name ) != 0 )
#else
	if( RemoveDirectoryA(
	     (LPCSTR) directory_name ) != 0 )
#endif
	{
		return( 1 );
	}
#else
	if( rmdir(
	     (const char *) directory_name ) == 0 )
	{
		return( 1 );
	}
#endif
	return( 0 );
}

/* Tests the export_handle_initialize function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_initialize(
      void )
{
	export_handle_t *export_handle  = NULL;
	libcerror_error_t *error        = NULL;
	int result                      = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	int number_of_malloc_fail_tests = 6;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "export_handle",
	 export_handle );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "export_handle",
	 export_handle );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = export_handle_initialize(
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

	export_handle = (export_handle_t *) 0x12345678UL;

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	export_handle = NULL;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test export_handle_initialize with malloc failing
		 */
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = export_handle_initialize(
		          &export_handle,
		          &error );

		if( nsfdb_test_malloc_attempts_before_fail != -1 )
		{
			nsfdb_test_malloc_attempts_before_fail = -1;

			if( export_handle != NULL )
			{
				export_handle_free(
				 &export_handle,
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
			 "export_handle",
			 export_handle );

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
		/* Test export_handle_initialize with memset failing
		 */
		nsfdb_test_memset_attempts_before_fail = test_number;

		result = export_handle_initialize(
		          &export_handle,
		          &error );

		if( nsfdb_test_memset_attempts_before_fail != -1 )
		{
			nsfdb_test_memset_attempts_before_fail = -1;

			if( export_handle != NULL )
			{
				export_handle_free(
				 &export_handle,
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
			 "export_handle",
			 export_handle );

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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_free function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_free(
      void )
{
	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;

	/* Test error cases
	 */
	result = export_handle_free(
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

	/* Test regular case
	 */
	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "export_handle",
	 export_handle );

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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_signal_abort function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_signal_abort(
      void )
{
	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;

	/* Test error cases
	 */
	result = export_handle_signal_abort(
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
	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_signal_abort(
	          export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = export_handle_free(
	          &export_handle,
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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_set_target_path function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_set_target_path(
      void )
{
	export_handle_t *export_handle  = NULL;
	libcerror_error_t *error        = NULL;
	int result                      = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memcpy_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test error cases
	 */
	result = export_handle_set_target_path(
	          NULL,
	          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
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

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test creating items export path without a target path
	 */
	result = export_handle_create_items_export_path(
	          export_handle,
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

	result = export_handle_set_target_path(
	          export_handle,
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
	result = export_handle_set_target_path(
	          export_handle,
	          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_set_target_path(
	          export_handle,
	          _SYSTEM_STRING( "" ),
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test export_handle_set_target_path with malloc failing
		 */
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = export_handle_set_target_path(
		          export_handle,
		          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
		          &error );

		if( nsfdb_test_malloc_attempts_before_fail != -1 )
		{
			nsfdb_test_malloc_attempts_before_fail = -1;
		}
		else
		{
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
	}
	for( test_number = 0;
	     test_number < number_of_memcpy_fail_tests;
	     test_number++ )
	{
		/* Test export_handle_set_target_path with memcpy failing
		 */
		nsfdb_test_memcpy_attempts_before_fail = test_number;

		result = export_handle_set_target_path(
		          export_handle,
		          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
		          &error );

		if( nsfdb_test_memcpy_attempts_before_fail != -1 )
		{
			nsfdb_test_memcpy_attempts_before_fail = -1;
		}
		else
		{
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
	}
#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	result = export_handle_free(
	          &export_handle,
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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_set_export_path function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_set_export_path(
      void )
{
	system_character_t *export_path = NULL;
	export_handle_t *export_handle  = NULL;
	libcerror_error_t *error        = NULL;
	size_t export_path_size         = 0;
	int result                      = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memcpy_fail_tests = 2;
	int test_number                 = 0;
#endif

	/* Test error cases
	 */
	result = export_handle_set_export_path(
	          NULL,
	          _SYSTEM_STRING( "base" ),
	          4,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
	          &export_path_size,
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

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_set_export_path(
	          export_handle,
	          NULL,
	          0,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
	          &export_path_size,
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

	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          (size_t) SSIZE_MAX + 1,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
	          &export_path_size,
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

	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          4,
	          NULL,
	          0,
	          &export_path,
	          &export_path_size,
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

	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          4,
	          _SYSTEM_STRING( ".export" ),
	          (size_t) SSIZE_MAX + 1,
	          &export_path,
	          &export_path_size,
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

	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          4,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          NULL,
	          &export_path_size,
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

	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          4,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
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
	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
	          28,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
	          &export_path_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "export_path",
	 export_path );

	NSFDB_TEST_ASSERT_EQUAL_SIZE(
	 "export_path_size",
	 export_path_size,
	 (size_t) 36 );

	/* Test replacing an already-allocated export path
	 */
	result = export_handle_set_export_path(
	          export_handle,
	          _SYSTEM_STRING( "base" ),
	          4,
	          _SYSTEM_STRING( ".export" ),
	          7,
	          &export_path,
	          &export_path_size,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_SIZE(
	 "export_path_size",
	 export_path_size,
	 (size_t) 12 );

	memory_free(
	 export_path );

	export_path      = NULL;
	export_path_size = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test export_handle_set_export_path with malloc failing
		 */
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = export_handle_set_export_path(
		          export_handle,
		          _SYSTEM_STRING( "base" ),
		          4,
		          _SYSTEM_STRING( ".export" ),
		          7,
		          &export_path,
		          &export_path_size,
		          &error );

		if( nsfdb_test_malloc_attempts_before_fail != -1 )
		{
			nsfdb_test_malloc_attempts_before_fail = -1;

			if( export_path != NULL )
			{
				memory_free(
				 export_path );

				export_path      = NULL;
				export_path_size = 0;
			}
		}
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "export_path",
			 export_path );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	for( test_number = 0;
	     test_number < number_of_memcpy_fail_tests;
	     test_number++ )
	{
		/* Test export_handle_set_export_path with memcpy failing
		 */
		nsfdb_test_memcpy_attempts_before_fail = test_number;

		result = export_handle_set_export_path(
		          export_handle,
		          _SYSTEM_STRING( "base" ),
		          4,
		          _SYSTEM_STRING( ".export" ),
		          7,
		          &export_path,
		          &export_path_size,
		          &error );

		if( nsfdb_test_memcpy_attempts_before_fail != -1 )
		{
			nsfdb_test_memcpy_attempts_before_fail = -1;

			if( export_path != NULL )
			{
				memory_free(
				 export_path );

				export_path      = NULL;
				export_path_size = 0;
			}
		}
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "export_path",
			 export_path );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	result = export_handle_free(
	          &export_handle,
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
	if( export_path != NULL )
	{
		memory_free(
		 export_path );
	}
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_create_items_export_path function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_create_items_export_path(
      void )
{
	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;

#if !defined( WINAPI )
	system_character_t long_target_path[ 512 ];

	size_t string_index            = 0;
#endif

	/* Test error cases
	 */
	result = export_handle_create_items_export_path(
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
	nsfdb_test_export_handle_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test creating items export path without a target path
	 */
	result = export_handle_create_items_export_path(
	          export_handle,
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

	result = export_handle_set_target_path(
	          export_handle,
	          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_create_items_export_path(
	          export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if !defined( WINAPI )

	/* Test error case where it cannot be determined if the items export path exists
	 * because the name is longer than the file system supports
	 */
	for( string_index = 0;
	     string_index < 511;
	     string_index++ )
	{
		long_target_path[ string_index ] = (system_character_t) 'a';
	}
	long_target_path[ 511 ] = 0;

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_set_target_path(
	          export_handle,
	          long_target_path,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_create_items_export_path(
	          export_handle,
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

	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* !defined( WINAPI ) */

	nsfdb_test_export_handle_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_open_input and export_handle_close_input functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_open_input(
      const system_character_t *source )
{
#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )
	libcdata_array_t *unique_name_key_table = NULL;
	libnsfdb_internal_file_t *internal_file = NULL;
#endif

	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;

	/* Test error cases
	 */
	result = export_handle_open_input(
	          NULL,
	          source,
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

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_open_input(
	          export_handle,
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

	result = export_handle_open_input(
	          export_handle,
	          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle_missing_source.nsf" ),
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

	result = export_handle_close_input(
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

	/* Test closing an input that was not opened
	 */
	result = export_handle_close_input(
	          export_handle,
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

	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test opening an existing source file
	 */
	if( source != NULL )
	{
		result = export_handle_initialize(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_open_input(
		          export_handle,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = export_handle_close_input(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = export_handle_free(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

	/* Test freeing an export handle with an input file that cannot be closed
	 */
	if( source != NULL )
	{
		result = export_handle_initialize(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_open_input(
		          export_handle,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* Closing the file fails without an UNK table
		 */
		internal_file                                   = (libnsfdb_internal_file_t *) export_handle->input_file;
		unique_name_key_table                           = internal_file->io_handle->unique_name_key_table;
		internal_file->io_handle->unique_name_key_table = NULL;

		result = export_handle_free(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		NSFDB_TEST_ASSERT_IS_NULL(
		 "export_handle",
		 export_handle );

		NSFDB_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		result = libcdata_array_free(
		          &unique_name_key_table,
		          (int (*)(intptr_t **, libcerror_error_t **)) &libnsfdb_unique_name_key_free,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )
	if( unique_name_key_table != NULL )
	{
		libcdata_array_free(
		 &unique_name_key_table,
		 (int (*)(intptr_t **, libcerror_error_t **)) &libnsfdb_unique_name_key_free,
		 NULL );
	}
#endif
	return( 0 );
}

/* Tests the export_handle_export_note and export_handle_export_note_values functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_export_note(
      void )
{
	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;

	/* Test error cases
	 */
	result = export_handle_export_note(
	          NULL,
	          NULL,
	          0,
	          0,
	          NULL,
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

	result = export_handle_export_note_values(
	          NULL,
	          NULL,
	          NULL,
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

	/* Test invocation with a NULL note
	 * The error retrieving the number of values is absorbed by
	 * export_handle_export_note that returns 1
	 */
	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_export_note(
	          export_handle,
	          NULL,
	          0,
	          1,
	          NULL,
	          0,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test export_handle_export_note_values with a NULL note
	 */
	result = export_handle_export_note_values(
	          export_handle,
	          NULL,
	          NULL,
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

	/* Test export_handle_export_notes with a NULL file
	 */
	result = export_handle_export_notes(
	          export_handle,
	          NULL,
	          NULL,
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

	result = export_handle_free(
	          &export_handle,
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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the export_handle_export_notes and export_handle_export_file functions
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_export(
      const system_character_t *source )
{
	FILE *notify_stream               = NULL;
	export_handle_t *export_handle    = NULL;
	libnsfdb_file_t *file             = NULL;
	libcerror_error_t *error          = NULL;
	int number_of_notes               = 0;
	int result                        = 0;

	/* Test error cases
	 */
	result = export_handle_export_notes(
	          NULL,
	          NULL,
	          NULL,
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

	result = export_handle_export_file(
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

	/* Test exporting the notes of an existing source file
	 */
	if( source != NULL )
	{
		notify_stream = tmpfile();

		NSFDB_TEST_ASSERT_IS_NOT_NULL(
		 "notify_stream",
		 notify_stream );

		if( notify_stream == NULL )
		{
			goto on_error;
		}
		nsfdb_test_export_handle_remove_directory(
		 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

		result = export_handle_initialize(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		( export_handle )->notify_stream = notify_stream;

		result = export_handle_set_target_path(
		          export_handle,
		          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_create_items_export_path(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_open_input(
		          export_handle,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		file = export_handle->input_file;

		result = export_handle_export_notes(
		          export_handle,
		          file,
		          export_handle->items_export_path,
		          export_handle->items_export_path_size,
		          NULL,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_close_input(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = export_handle_free(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		nsfdb_test_export_handle_remove_directory(
		 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

		/* Test export_handle_export_file
		 */
		result = export_handle_initialize(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		( export_handle )->notify_stream = notify_stream;

		result = export_handle_set_target_path(
		          export_handle,
		          _SYSTEM_STRING( "tmp_nsfdb_test_export_handle" ),
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_create_items_export_path(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_open_input(
		          export_handle,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = export_handle_export_file(
		          export_handle,
		          NULL,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* Test export_handle_create_items_export_path when directory exists
		 */
		result = export_handle_create_items_export_path(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		/* Test export_handle_export_file when directory already exists
		 */
		result = export_handle_export_file(
		          export_handle,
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

		nsfdb_test_export_handle_remove_directory(
		 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

		/* Test export_handle_export_file with abort signaled
		 */
		result = libnsfdb_file_get_number_of_notes(
		          export_handle->input_file,
		          LIBNSFDB_NOTE_TYPE_ALL,
		          &number_of_notes,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		export_handle->abort = 1;

		result = export_handle_export_file(
		          export_handle,
		          NULL,
		          &error );

		if( number_of_notes > 0 )
		{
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
		else
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			NSFDB_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "export_handle->abort",
		 export_handle->abort,
		 0 );

		result = export_handle_close_input(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = export_handle_free(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		nsfdb_test_export_handle_remove_directory(
		 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

		fclose(
		 notify_stream );

		notify_stream = NULL;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( export_handle != NULL )
	{
		export_handle_close_input(
		 export_handle,
		 NULL );

		export_handle_free(
		 &export_handle,
		 NULL );
	}
	if( notify_stream != NULL )
	{
		fclose(
		 notify_stream );
	}
	nsfdb_test_export_handle_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_export_handle.export" ) );

	return( 0 );
}

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

/* Tests the export_handle_export_note_values function with a note that has values
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_export_note_values(
      void )
{
	libnsfdb_internal_note_t internal_note;

	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int result                     = 0;
	int verbose                    = 0;

	/* Initialize test with a note that has 2 values
	 */
	if( memory_set(
	     &internal_note,
	     0,
	     sizeof( libnsfdb_internal_note_t ) ) == NULL )
	{
		return( 0 );
	}
	result = libcdata_array_initialize(
	          &( internal_note.values ),
	          2,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_initialize(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = export_handle_export_note_values(
	          export_handle,
	          (libnsfdb_note_t *) &internal_note,
	          NULL,
	          0,
	          NULL,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that the error of a note without values is printed and freed in verbose mode
	 */
	verbose            = libcnotify_verbose;
	libcnotify_verbose = 1;

	result = export_handle_export_note(
	          export_handle,
	          NULL,
	          0,
	          1,
	          NULL,
	          0,
	          NULL,
	          &error );

	libcnotify_verbose = verbose;

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = export_handle_free(
	          &export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libcdata_array_free(
	          &( internal_note.values ),
	          NULL,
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
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	if( internal_note.values != NULL )
	{
		libcdata_array_free(
		 &( internal_note.values ),
		 NULL,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT ) */

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests the export_handle_export_notes function with malloc failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_export_handle_export_notes_memory_errors(
      const system_character_t *source )
{
	FILE *notify_stream            = NULL;
	export_handle_t *export_handle = NULL;
	libcerror_error_t *error       = NULL;
	int has_failed                 = 0;
	int result                     = 0;
	int test_number                = 0;

	/* Initialize test
	 */
	notify_stream = tmpfile();

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "notify_stream",
	 notify_stream );

	for( test_number = 0;
	     test_number < 256;
	     test_number++ )
	{
		result = export_handle_initialize(
		          &export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		export_handle->notify_stream = notify_stream;

		result = export_handle_open_input(
		          export_handle,
		          source,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = export_handle_export_notes(
		          export_handle,
		          export_handle->input_file,
		          NULL,
		          0,
		          NULL,
		          &error );

		has_failed = ( nsfdb_test_malloc_attempts_before_fail == -1 );

		nsfdb_test_malloc_attempts_before_fail = -1;

		if( has_failed == 0 )
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		/* A failure to read the values of a note is not considered an error
		 */
		if( result != 1 )
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			NSFDB_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );
		}
		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
		result = export_handle_close_input(
		          export_handle,
		          &error );

		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = export_handle_free(
		          &export_handle,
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

	fclose(
	 notify_stream );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( export_handle != NULL )
	{
		export_handle_free(
		 &export_handle,
		 NULL );
	}
	if( notify_stream != NULL )
	{
		fclose(
		 notify_stream );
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
	system_character_t *source = NULL;
	system_integer_t option    = 0;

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

	NSFDB_TEST_RUN(
	 "export_handle_initialize",
	 nsfdb_test_export_handle_initialize );

	NSFDB_TEST_RUN(
	 "export_handle_free",
	 nsfdb_test_export_handle_free );

	NSFDB_TEST_RUN(
	 "export_handle_signal_abort",
	 nsfdb_test_export_handle_signal_abort );

	NSFDB_TEST_RUN(
	 "export_handle_set_target_path",
	 nsfdb_test_export_handle_set_target_path );

	NSFDB_TEST_RUN(
	 "export_handle_set_export_path",
	 nsfdb_test_export_handle_set_export_path );

	NSFDB_TEST_RUN(
	 "export_handle_create_items_export_path",
	 nsfdb_test_export_handle_create_items_export_path );

	NSFDB_TEST_RUN(
	 "export_handle_export_note",
	 nsfdb_test_export_handle_export_note );

#if defined( __GNUC__ ) && !defined( LIBNSFDB_DLL_IMPORT )

	NSFDB_TEST_RUN(
	 "export_handle_export_note_values",
	 nsfdb_test_export_handle_export_note_values );

#endif

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		NSFDB_TEST_RUN_WITH_ARGS(
		 "export_handle_open_input",
		 nsfdb_test_export_handle_open_input,
		 source );

		NSFDB_TEST_RUN_WITH_ARGS(
		 "export_handle_export_notes",
		 nsfdb_test_export_handle_export,
		 source );

#if defined( HAVE_NSFDB_TEST_MEMORY )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "export_handle_export_notes memory errors",
		 nsfdb_test_export_handle_export_notes_memory_errors,
		 source );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */
	}
#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
