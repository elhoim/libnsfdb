/*
 * Tools nsfdbexport main functions test program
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

#include "../nsfdbtools/export_handle.h"
#include "../nsfdbtools/nsfdbtools_getopt.h"
#include "../nsfdbtools/nsfdbtools_libcpath.h"
#include "../nsfdbtools/nsfdbtools_signal.h"

/* The build defines main and wmain as nsfdbexport_main to rename the main function of nsfdbexport.c
 */
#undef main
#undef wmain

#define NSFDB_TEST_TOOLS_OUTPUT_SIZE	16384

int nsfdbexport_main(
     int argc,
     system_character_t * const argv[] );

void nsfdbexport_signal_handler(
      nsfdbtools_signal_t signal );

extern export_handle_t *nsfdbexport_export_handle;
extern int nsfdbexport_abort;

/* Runs the nsfdbexport main function and captures its output
 * Returns the exit status of the main function or -1 on error
 */
int nsfdb_test_tools_nsfdbexport_run(
     int argc,
     system_character_t * const argv[],
     char *output )
{
#if defined( WINAPI )
	output[ 0 ] = 0;
	optind      = 1;

	return( nsfdbexport_main(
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

		result = nsfdbexport_main(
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
int nsfdb_test_tools_nsfdbexport_has_message(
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

/* Runs the nsfdbexport main function and checks its exit status and output
 * Returns 1 if both match or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_check(
     int argc,
     system_character_t * const argv[],
     int expected_result,
     const char *expected_message )
{
	char output[ NSFDB_TEST_TOOLS_OUTPUT_SIZE ];

	int result = 0;

	result = nsfdb_test_tools_nsfdbexport_run(
	          argc,
	          argv,
	          output );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 expected_result );

	result = nsfdb_test_tools_nsfdbexport_has_message(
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

/* Removes an (empty) export directory in the current working directory
 */
void nsfdb_test_tools_nsfdbexport_remove_directory(
      const system_character_t *directory_name )
{
#if defined( WINAPI )
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	RemoveDirectoryW(
	 (LPCWSTR) directory_name );
#else
	RemoveDirectoryA(
	 (LPCSTR) directory_name );
#endif
#else
	rmdir(
	 (const char *) directory_name );
#endif
}

/* Tests the nsfdbexport main function with options and without a source file
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_options(
     void )
{
	system_character_t *argument_values[ 6 ];

#if !defined( WINAPI )
	system_character_t long_target_path[ 512 ];

	size_t string_index = 0;
#endif
	int result = 0;

	/* Remove an export directory left behind by an earlier run
	 */
	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

	/* Test the options
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbexport" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-z" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Invalid argument:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-h" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Use nsfdbexport to" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-V" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Copyright" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-v" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Missing source file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = nsfdb_test_tools_nsfdbexport_check(
	          1,
	          argument_values,
	          EXIT_FAILURE,
	          "Missing source file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a missing source file, without and with a target path
	 */
	argument_values[ 1 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport_missing_source.nsf" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to open file:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 3 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport_missing_source.nsf" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to open file:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a log file in a directory that does not exist
	 */
	argument_values[ 1 ] = _SYSTEM_STRING( "-l" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport_missing/log" );
	argument_values[ 3 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 4 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 5 ] = _SYSTEM_STRING( "missing.nsf" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          6,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to open log file:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if !defined( WINAPI )

	/* Test a target path that is longer than the file system supports
	 */
	for( string_index = 0;
	     string_index < 511;
	     string_index++ )
	{
		long_target_path[ string_index ] = (system_character_t) 'a';
	}
	long_target_path[ 511 ] = 0;

	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = long_target_path;
	argument_values[ 3 ] = _SYSTEM_STRING( "missing.nsf" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to create items export path." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* !defined( WINAPI ) */

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the nsfdbexport signal handler
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_signal_handler(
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

	nsfdbexport_signal_handler(
	 (nsfdbtools_signal_t) 0 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbexport_abort",
	 nsfdbexport_abort,
	 1 );

	nsfdbexport_abort = 0;

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	/* Test with a handle
	 */
	result = export_handle_initialize(
	          &nsfdbexport_export_handle,
	          &error );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_NSFDB_TEST_MEMORY )
	nsfdb_test_close_attempts_before_fail = 0;
#endif
	nsfdbexport_signal_handler(
	 (nsfdbtools_signal_t) 0 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbexport_abort",
	 nsfdbexport_abort,
	 1 );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "nsfdbexport_export_handle->abort",
	 nsfdbexport_export_handle->abort,
	 1 );

	nsfdbexport_abort = 0;

	result = export_handle_free(
	          &nsfdbexport_export_handle,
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
	result = nsfdb_test_tools_nsfdbexport_has_message(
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
	if( nsfdbexport_export_handle != NULL )
	{
		export_handle_free(
		 &nsfdbexport_export_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the nsfdbexport main function with a source file
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_source(
     system_character_t *source )
{
	system_character_t *argument_values[ 6 ];
	system_character_t export_path[ 1024 ];

	system_character_t *source_name = NULL;
	size_t source_name_length       = 0;
	int result                      = 0;

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

	/* Test exporting a source file with a log file
	 */
	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbexport" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-l" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.log" );
	argument_values[ 3 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 4 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 5 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          6,
	          argument_values,
	          EXIT_SUCCESS,
	          "Export completed." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test exporting to an export path that already exists
	 */
	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 3 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "already exists." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

	/* Test exporting to a target path in a directory that does not exist
	 */
	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport_missing/target" );
	argument_values[ 3 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to export file." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test an aborted export
	 */
	nsfdbexport_abort = 1;

	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 3 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "Export aborted." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

	nsfdbexport_abort = 0;

	/* Test exporting without a target path, which exports to the current working directory
	 */
	source_name = system_string_search_character_reverse(
	               source,
	               (system_character_t) LIBCPATH_SEPARATOR,
	               system_string_length(
	                source ) );

	if( source_name == NULL )
	{
		source_name = source;
	}
	else
	{
		source_name++;
	}
	source_name_length = system_string_length(
	                      source_name );

	if( source_name_length > ( 1024 - 8 ) )
	{
		goto on_error;
	}
	if( ( system_string_copy(
	       export_path,
	       source_name,
	       source_name_length ) == NULL )
	 || ( system_string_copy(
	       &( export_path[ source_name_length ] ),
	       _SYSTEM_STRING( ".export" ),
	       8 ) == NULL ) )
	{
		goto on_error;
	}
	nsfdb_test_tools_nsfdbexport_remove_directory(
	 export_path );

	argument_values[ 1 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          2,
	          argument_values,
	          EXIT_SUCCESS,
	          "Export completed." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 export_path );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	/* Test with closing the source file failing
	 */
	nsfdb_test_close_attempts_before_fail = 0;

	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 3 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          4,
	          argument_values,
	          EXIT_FAILURE,
	          "Error closing file:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

	/* Test with closing the log file failing
	 */
	nsfdb_test_fclose_attempts_before_fail = 0;

	argument_values[ 1 ] = _SYSTEM_STRING( "-l" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.log" );
	argument_values[ 3 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 4 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 5 ] = source;

	result = nsfdb_test_tools_nsfdbexport_check(
	          6,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to close log file:" );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

	remove(
	 "tmp_nsfdb_test_tools_nsfdbexport.log" );

	return( 1 );

on_error:
	return( 0 );
}

#if defined( HAVE_NSFDB_TEST_MEMORY )

/* Tests the nsfdbexport main function with failing initialization
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_initialize_errors(
     void )
{
	system_character_t *argument_values[ 2 ];

	int result = 0;

	/* Test with setvbuf failing for stdout and for stderr
	 */
	nsfdb_test_setvbuf_attempts_before_fail = 0;

	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbexport" );

	result = nsfdb_test_tools_nsfdbexport_check(
	          1,
	          argument_values,
	          EXIT_FAILURE,
	          "Unable to initialize output settings." );

	NSFDB_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	nsfdb_test_setvbuf_attempts_before_fail = 1;

	result = nsfdb_test_tools_nsfdbexport_check(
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

/* Tests the nsfdbexport main function with malloc failing
 * Returns 1 if successful or 0 if not
 */
int nsfdb_test_tools_nsfdbexport_memory_errors(
     system_character_t *source )
{
	system_character_t *argument_values[ 4 ];
	char output[ NSFDB_TEST_TOOLS_OUTPUT_SIZE ];

	int has_failed         = 0;
	int message_found      = 0;
	int number_of_failures = 0;
	int result             = 0;
	int test_number        = 0;

	argument_values[ 0 ] = _SYSTEM_STRING( "nsfdbexport" );
	argument_values[ 1 ] = _SYSTEM_STRING( "-t" );
	argument_values[ 2 ] = _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport" );
	argument_values[ 3 ] = source;

	for( test_number = 0;
	     test_number < 512;
	     test_number++ )
	{
		nsfdb_test_tools_nsfdbexport_remove_directory(
		 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

		nsfdb_test_malloc_attempts_before_fail = test_number;

		result = nsfdb_test_tools_nsfdbexport_run(
		          4,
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
			result = nsfdb_test_tools_nsfdbexport_has_message(
			          output,
			          "Export completed." );

			NSFDB_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		if( nsfdb_test_tools_nsfdbexport_has_message(
		     output,
		     "Unable to set target path." ) == 1 )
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
	nsfdb_test_tools_nsfdbexport_remove_directory(
	 _SYSTEM_STRING( "tmp_nsfdb_test_tools_nsfdbexport.export" ) );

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
	 "nsfdbexport options",
	 nsfdb_test_tools_nsfdbexport_options );

	NSFDB_TEST_RUN(
	 "nsfdbexport_signal_handler",
	 nsfdb_test_tools_nsfdbexport_signal_handler );

#if defined( HAVE_NSFDB_TEST_MEMORY )

	NSFDB_TEST_RUN(
	 "nsfdbexport initialize errors",
	 nsfdb_test_tools_nsfdbexport_initialize_errors );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

#if !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 )
	if( source != NULL )
	{
		NSFDB_TEST_RUN_WITH_ARGS(
		 "nsfdbexport with source",
		 nsfdb_test_tools_nsfdbexport_source,
		 source );

#if defined( HAVE_NSFDB_TEST_MEMORY )

		NSFDB_TEST_RUN_WITH_ARGS(
		 "nsfdbexport memory errors",
		 nsfdb_test_tools_nsfdbexport_memory_errors,
		 source );

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */
	}
#endif /* !defined( __BORLANDC__ ) || ( __BORLANDC__ >= 0x0560 ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}
