/*
 * System functions for testing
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

#include "nsfdb_test_system.h"

#if defined( HAVE_NSFDB_TEST_MEMORY )

#if !defined( __USE_GNU )
#define __USE_GNU
#include <dlfcn.h>
#undef __USE_GNU
#else
#include <dlfcn.h>
#endif

#include <signal.h>

static int (*nsfdb_test_real_close)(int)                           = NULL;
static int (*nsfdb_test_real_fclose)(FILE *)                       = NULL;
static int (*nsfdb_test_real_setvbuf)(FILE *, char *, int, size_t) = NULL;
static void (*(*nsfdb_test_real_signal)(int, void (*)(int)))(int)  = NULL;

int nsfdb_test_close_attempts_before_fail   = -1;
int nsfdb_test_close_number_of_failures     = 1;
int nsfdb_test_fclose_attempts_before_fail  = -1;
int nsfdb_test_setvbuf_attempts_before_fail = -1;
int nsfdb_test_signal_attempts_before_fail  = -1;

/* Determines if a function should fail
 * Returns 1 if the function should fail or 0 if not
 */
static int nsfdb_test_system_fail(
            int *attempts_before_fail )
{
	if( *attempts_before_fail == 0 )
	{
		*attempts_before_fail = -1;

		return( 1 );
	}
	else if( *attempts_before_fail > 0 )
	{
		*attempts_before_fail -= 1;
	}
	return( 0 );
}

/* Custom close for testing error cases, the file descriptor is not closed on failure
 * Returns 0 if successful or -1 on error
 */
int close(
     int file_descriptor )
{
	if( nsfdb_test_real_close == NULL )
	{
		nsfdb_test_real_close = dlsym(
		                         RTLD_NEXT,
		                         "close" );
	}
	if( nsfdb_test_close_attempts_before_fail == 0 )
	{
		nsfdb_test_close_number_of_failures--;

		if( nsfdb_test_close_number_of_failures <= 0 )
		{
			nsfdb_test_close_attempts_before_fail = -1;
			nsfdb_test_close_number_of_failures   = 1;
		}
		return( -1 );
	}
	else if( nsfdb_test_close_attempts_before_fail > 0 )
	{
		nsfdb_test_close_attempts_before_fail--;
	}
	return( nsfdb_test_real_close(
	         file_descriptor ) );
}

/* Custom fclose for testing error cases, the stream is not closed on failure
 * Returns 0 if successful or EOF on error
 */
int fclose(
     FILE *stream )
{
	if( nsfdb_test_real_fclose == NULL )
	{
		nsfdb_test_real_fclose = dlsym(
		                          RTLD_NEXT,
		                          "fclose" );
	}
	if( nsfdb_test_system_fail(
	     &nsfdb_test_fclose_attempts_before_fail ) != 0 )
	{
		return( EOF );
	}
	return( nsfdb_test_real_fclose(
	         stream ) );
}

/* Custom setvbuf for testing error cases
 * Returns 0 if successful or non-zero on error
 */
int setvbuf(
     FILE *stream,
     char *buffer,
     int mode,
     size_t size )
{
	if( nsfdb_test_real_setvbuf == NULL )
	{
		nsfdb_test_real_setvbuf = dlsym(
		                           RTLD_NEXT,
		                           "setvbuf" );
	}
	if( nsfdb_test_system_fail(
	     &nsfdb_test_setvbuf_attempts_before_fail ) != 0 )
	{
		return( -1 );
	}
	return( nsfdb_test_real_setvbuf(
	         stream,
	         buffer,
	         mode,
	         size ) );
}

/* Custom signal for testing error cases
 * Returns the previous signal handler or SIG_ERR on error
 */
void (*signal(
       int signal_number,
       void (*signal_handler)(int) ))(int)
{
	if( nsfdb_test_real_signal == NULL )
	{
		nsfdb_test_real_signal = dlsym(
		                          RTLD_NEXT,
		                          "signal" );
	}
	if( nsfdb_test_system_fail(
	     &nsfdb_test_signal_attempts_before_fail ) != 0 )
	{
		return( SIG_ERR );
	}
	return( nsfdb_test_real_signal(
	         signal_number,
	         signal_handler ) );
}

#endif /* defined( HAVE_NSFDB_TEST_MEMORY ) */

