/*
 * Library notification functions test program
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
#include <file_stream.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "nsfdb_test_libcerror.h"
#include "nsfdb_test_libnsfdb.h"
#include "nsfdb_test_macros.h"
#include "nsfdb_test_memory.h"
#include "nsfdb_test_system.h"
#include "nsfdb_test_unused.h"

/* Tests the libnsfdb_notify_set_verbose function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_notify_set_verbose(
     void )
{
	/* Test invocation of function only
	 */
	libnsfdb_notify_set_verbose(
	 0 );

	return( 1 );
}

/* Tests the libnsfdb_notify_set_stream function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_notify_set_stream(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libnsfdb_notify_set_stream(
	          NULL,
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
	/* TODO test libcnotify_stream_set failure
	 */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libnsfdb_notify_stream_open function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_notify_stream_open(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libnsfdb_notify_stream_open(
	          "notify_stream.log",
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
	result = libnsfdb_notify_stream_open(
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

	/* Clean up
	 */
	result = libnsfdb_notify_stream_close(
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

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

/* Tests the libnsfdb_notify_stream_close function
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_notify_stream_close(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libnsfdb_notify_stream_close(
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	NSFDB_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	/* TODO test libcnotify_stream_close failure
	 */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests the libnsfdb_notify functions with fclose failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_notify_close_errors(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = libnsfdb_notify_stream_open(
	          "notify_stream.log",
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test with closing the stream opened by the library failing
	 */
	nsfdb_test_fclose_attempts_before_fail = 0;

	result = libnsfdb_notify_set_stream(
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

	nsfdb_test_fclose_attempts_before_fail = 0;

	result = libnsfdb_notify_stream_close(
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
	result = libnsfdb_notify_stream_close(
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	remove(
	 "notify_stream.log" );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc NSFDB_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] NSFDB_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc NSFDB_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] NSFDB_TEST_ATTRIBUTE_UNUSED )
#endif
{
	NSFDB_TEST_UNREFERENCED_PARAMETER( argc )
	NSFDB_TEST_UNREFERENCED_PARAMETER( argv )

	NSFDB_TEST_RUN(
	 "libnsfdb_notify_set_verbose",
	 nsfdb_test_notify_set_verbose )

	NSFDB_TEST_RUN(
	 "libnsfdb_notify_set_stream",
	 nsfdb_test_notify_set_stream )

	NSFDB_TEST_RUN(
	 "libnsfdb_notify_stream_open",
	 nsfdb_test_notify_stream_open )

	NSFDB_TEST_RUN(
	 "libnsfdb_notify_stream_close",
	 nsfdb_test_notify_stream_close )

#if defined( HAVE_NSFDB_TEST_MEMORY )

	NSFDB_TEST_RUN(
	 "libnsfdb_notify close errors",
	 nsfdb_test_notify_close_errors )

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

