/*
 * Tools nsfdbinfo main functions test program
 *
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
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "nsfdb_test_libcerror.h"
#include "nsfdb_test_libcnotify.h"
#include "nsfdb_test_libnsfdb.h"
#include "nsfdb_test_macros.h"
#include "nsfdb_test_memory.h"
#include "nsfdb_test_system.h"
#include "nsfdb_test_unused.h"

#include "../nsfdbtools/info_handle.h"
#include "../nsfdbtools/nsfdbtools_getopt.h"
#include "../nsfdbtools/nsfdbtools_signal.h"

/* The build defines main and wmain as nsfdbinfo_main to rename the main function of nsfdbinfo.c
 */
#undef main
#undef wmain

#define NSFDB_TEST_TOOLS_OUTPUT_SIZE	16384

int nsfdbinfo_main(
     int argc,
     system_character_t * const argv[] );

void nsfdbinfo_signal_handler(
      nsfdbtools_signal_t signal );

extern info_handle_t *nsfdbinfo_info_handle;
extern int nsfdbinfo_abort;

/* Runs the nsfdbinfo main function and captures its output
 * Returns the exit status of the main function or -1 on error
 */
int nsfdb_test_tools_nsfdbinfo_run(
     int argc,
     system_character_t * const argv[],
     char *output )
{
#if defined( WINAPI )
	output[ 0 ] = 0;
	optind      = 1;

	return( nsfdbinfo_main(
	         argc,
	         argv ) );
#else
	FILE *output_stream   = NULL;
	size_t read_count     = 0;
	int result            = -1;
	int stderr_descriptor = -1;
	int stdout_descriptor = -1;

	output[ 0 ] = 0;

	output_stream = tmpfile();

	if( output_stream == NULL )
	{
		return( -1 );
	}
	fflush(
	 stdout );
	fflush(
	 stderr );

	stdout_descriptor = dup(
	                     1 );
	stderr_descriptor = dup(
	                     2 );

	if( ( stdout_descriptor != -1 )
	 && ( stderr_descriptor != -1 )
	 && ( dup2(
	       fileno(
	        output_stream ),
	       1 ) != -1 )
	 && ( dup2(
	       fileno(
	        output_stream ),
	       2 ) != -1 ) )
	{
		optind = 1;

		result = nsfdbinfo_main(
		          argc,
		          argv );

		fflush(
		 stdout );
		fflush(
		 stderr );
	}
	/* Restore stdout and stderr, also if they could not be redirected
	 */
	if( stdout_descriptor != -1 )
	{
		if( dup2(
		     stdout_descriptor,
		     1 ) == -1 )
		{
			result = -1;
		}
		close(
		 stdout_descriptor );
	}
	if( stderr_descriptor != -1 )
	{
		if( dup2(
		     stderr_descriptor,
		     2 ) == -1 )
		{
			result = -1;
		}
		close(
		 stderr_descriptor );
	}
	rewind(
	 output_stream );

	read_count = file_stream_read(
	              output_stream,
	              output,
	              NSFDB_TEST_TOOLS_OUTPUT_SIZE - 1 );

	output[ read_count ] = 0;

	file_stream_close(
	 output_stream );

	return( result );
#endif /* defined( WINAPI ) */
}

/* Determines if the captured output contains a message
 * Returns 1 if the output contains the message, or cannot be captured, and 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_has_message(
     const char *output NSFDB_TEST_ATTRIBUTE_UNUSED,
     const char *message NSFDB_TEST_ATTRIBUTE_UNUSED )
{
#if !defined( WINAPI )
	if( narrow_string_search_string(
	     output,
	     message,
	     NSFDB_TEST_TOOLS_OUTPUT_SIZE ) == NULL )
	{
		return( 0 );
	}
#else
	NSFDB_TEST_UNREFERENCED_PARAMETER( output )
	NSFDB_TEST_UNREFERENCED_PARAMETER( message )
#endif
	return( 1 );
}

/* Runs the nsfdbinfo main function and checks its exit status and output
 * Returns 1 if both match or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_check(
     int argc,
     system_character_t * const argv[],
     int expected_result,
     const char *expected_message )
{
	char output[ NSFDB_TEST_TOOLS_OUTPUT_SIZE ];

	int result = 0;

	result = nsfdb_test_tools_nsfdbinfo_run(
	          argc,
	          argv,
	          output );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 expected_result );

	result = nsfdb_test_tools_nsfdbinfo_has_message(
	          output,
	          expected_message );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 expected_message,
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the nsfdbinfo main function with options and without a source file
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_options(
     void )
{
	system_character_t *argument_values[ 3 ];

	int result = 0;

	/* Test the options
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbinfo" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-z" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Invalid argument:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-h" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Use nsfdbinfo to" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-V" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Copyright" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-v" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Missing source file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          1,
	          argument_values,
	          EXIT_FAILURE,
	          "Missing source file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbinfo_missing_source.nsf" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to open source file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the nsfdbinfo signal handler
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_signal_handler(
     void )
{
	char output[ 512 ];

	libcerror_error_t *error = NULL;
	FILE *notify_stream      = NULL;
	size_t read_count        = 0;
	int result               = 0;

	/* Initialize test with the notifications of the signal handler written to a temporary file
	 */
	notify_stream = tmpfile();

	NSFDB_TEST_ASSERT_IS_NOT_NULL(
	 "notify_stream",
	 notify_stream );

	libcnotify_stream_set(
	 notify_stream,
	 NULL );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	/* Test without a handle and with closing stdin failing
	 */
	nsfdb_test_close_attempts_before_fail = 0;

	nsfdbinfo_signal_handler(
	 (nsfdbtools_signal_t) 0 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbinfo_abort",
	 nsfdbinfo_abort,
	 1 );

	nsfdbinfo_abort = 0;

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	/* Test with a handle
	 */
	result = info_handle_initialize(
	          &nsfdbinfo_info_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_NSFDB_TEST_MEMORY )
	nsfdb_test_close_attempts_before_fail = 0;
#endif
	nsfdbinfo_signal_handler(
	 (nsfdbtools_signal_t) 0 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbinfo_abort",
	 nsfdbinfo_abort,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbinfo_info_handle->abort",
	 nsfdbinfo_info_handle->abort,
	 1 );

	nsfdbinfo_abort = 0;

	result = info_handle_free(
	          &nsfdbinfo_info_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	libcnotify_stream_set(
	 stderr,
	 NULL );

	rewind(
	 notify_stream );

	read_count = file_stream_read(
	              notify_stream,
	              output,
	              511 );

	output[ read_count ] = 0;

#if defined( HAVE_NSFDB_TEST_MEMORY )
	result = nsfdb_test_tools_nsfdbinfo_has_message(
	          output,
	          "unable to close stdin." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );
#endif
	file_stream_close(
	 notify_stream );

	return( 1 );

on_error:
	libcnotify_stream_set(
	 stderr,
	 NULL );

	if( notify_stream != NULL )
	{
		file_stream_close(
		 notify_stream );
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( nsfdbinfo_info_handle != NULL )
	{
		info_handle_free(
		 &nsfdbinfo_info_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the nsfdbinfo main function with a source file
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_source(
     system_character_t *source )
{
	system_character_t *argument_values[ 3 ];

	int result = 0;

	/* Test printing the information of a source file
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbinfo" );
	argument_values[ 1 ] = source;

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Notes Storage Facility information:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	/* Test with closing the source file failing
	 */
	nsfdb_test_close_attempts_before_fail = 0;

	argument_values[ 1 ] = source;

	result = nsfdb_test_tools_nsfdbinfo_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to close info handle." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	return( 1 );

on_error:
	return( 0 );
}

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests the nsfdbinfo main function with failing initialization
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_initialize_errors(
     void )
{
	system_character_t *argument_values[ 2 ];

	int result = 0;

	/* Test with setvbuf failing for stdout and for stderr
	 */
	nsfdb_test_setvbuf_attempts_before_fail = 0;

	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbinfo" );

	result = nsfdb_test_tools_nsfdbinfo_check(
	          1,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to initialize output settings." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_setvbuf_attempts_before_fail = 1;

	result = nsfdb_test_tools_nsfdbinfo_check(
	          1,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to initialize output settings." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the nsfdbinfo main function with malloc failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbinfo_memory_errors(
     system_character_t *source )
{
	system_character_t *argument_values[ 2 ];
	char output[ NSFDB_TEST_TOOLS_OUTPUT_SIZE ];

	int has_failed         = 0;
	int message_found      = 0;
	int number_of_failures = 0;
	int result             = 0;
	int test_number        = 0;

	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbinfo" );
	argument_values[ 1 ] = source;

	for( test_number = 0;
	     test_number < 512;
	     test_number++ )
	{
		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = nsfdb_test_tools_nsfdbinfo_run(
		          2,
		          argument_values,
		          output );

		has_failed = ( nsfdb_test_malloc_attempts_before_fail == -1 );

		nsfdb_test_malloc_attempts_before_fail = -1;

		if( has_failed == 0 )
		{
			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 EXIT_SUCCESS );

			break;
		}
		number_of_failures++;

		/* Not every failure of malloc is an error, such as that of a stream buffer
		 */
		if( result == EXIT_SUCCESS )
		{
			result = nsfdb_test_tools_nsfdbinfo_has_message(
			          output,
			          "Notes Storage Facility information:" );

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		if( nsfdb_test_tools_nsfdbinfo_has_message(
		     output,
		     "Unable to initialize info handle." ) == 1 )
		{
			message_found = 1;
		}
	}
	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "has_failed",
	 has_failed,
	 0 );

	/* Without replaceable memory functions no failure is triggered
	 */
	if( number_of_failures > 0 )
	{
		NSFDB_TEST_ASSERT_EQUAL_INT(
		 "message_found",
		 message_found,
		 1 );
	}
	return( 1 );

on_error:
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

	if( argc > 1 )
	{
		source = argv[ 1 ];
	}

	NSFDB_TEST_RUN(
	 "nsfdbinfo options",
	 nsfdb_test_tools_nsfdbinfo_options );

	NSFDB_TEST_RUN(
	 "nsfdbinfo_signal_handler",
	 nsfdb_test_tools_nsfdbinfo_signal_handler );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	NSFDB_TEST_RUN(
	 "nsfdbinfo initialize errors",
	 nsfdb_test_tools_nsfdbinfo_initialize_errors );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		NSFDB_TEST_RUN_WITH_ARGS(
		 "nsfdbinfo with source",
		 nsfdb_test_tools_nsfdbinfo_source,
		 source );

#if defined( HAVE_NSFDB_TEST_MEMORY )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "nsfdbinfo memory errors",
		 nsfdb_test_tools_nsfdbinfo_memory_errors,
		 source );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */
	}
#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
