#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "adflib.h"
#include "common.h"
#include "log.h"


int main(int argc, char *argv[])
{
    (void) argc, (void) argv;
    int status = 0;

    log_init( stderr, 1 );
    adfLibInit();

    struct AdfDevice * const dev =
        adfDevCreate( "dump", "set_entry_date.adf", 80, 2, 11 );
    if ( ! dev ) {
        log_error( "can't create device\n" );
        status = 1;
        goto cleanup_env;
    }

    if ( adfCreateFlop( dev, "dates", ADF_DOSFS_FFS ) != ADF_RC_OK ) {
        log_error( "can't create floppy\n" );
        status = 1;
        goto cleanup_dev;
    }

    struct AdfVolume * const vol = adfVolMount( dev, 0, ADF_ACCESS_MODE_READWRITE );
    if ( ! vol ) {
        log_error( "can't mount volume\n" );
        status = 1;
        goto cleanup_dev;
    }

    if ( adfCreateDir( vol, vol->curDirPtr, "adir" ) != ADF_RC_OK ) {
        log_error( "can't create dir\n" );
        status = 1;
        goto cleanup_vol;
    }
    struct AdfFile * const fic = adfFileOpen( vol, "afile", ADF_FILE_MODE_WRITE );
    if ( ! fic ) {
        log_error( "can't create file\n" );
        status = 1;
        goto cleanup_vol;
    }
    unsigned char buf[1] = { 0 };
    adfFileWrite( fic, 1, buf );
    adfFileClose( fic );

    // 22.05.1990 12:34:56.24  (a known, deterministic timestamp)
    int32_t const days  = 4524;   // 22 May 1990, amiga epoch 1.1.1978
    int32_t const mins  = 12 * 60 + 34;
    int32_t const ticks = 56 * 50 + 24;

    if ( adfSetEntryDate( vol, vol->curDirPtr, "adir", days, mins, ticks ) != ADF_RC_OK ) {
        log_error( "adfSetEntryDate failed (dir)\n" );
        status = 1;
        goto cleanup_vol;
    }
    if ( adfSetEntryDate( vol, vol->curDirPtr, "afile", days, mins, ticks ) != ADF_RC_OK ) {
        log_error( "adfSetEntryDate failed (file)\n" );
        status = 1;
        goto cleanup_vol;
    }

    // verify the values were written
    struct AdfEntryBlock eb;
    ADF_SECTNUM const dir_sect = adfGetEntryBlockNum( vol, vol->curDirPtr, "adir" );
    ADF_SECTNUM const file_sect = adfGetEntryBlockNum( vol, vol->curDirPtr, "afile" );
    if ( dir_sect == -1 || file_sect == -1 ) {
        log_error( "entries not found\n" );
        status = 1;
        goto cleanup_vol;
    }
    if ( adfReadEntryBlock( vol, dir_sect, &eb ) != ADF_RC_OK ||
         eb.days != days || eb.mins != mins || eb.ticks != ticks )
    {
        log_error( "dir date not set (days %d=%d mins %d=%d ticks %d=%d)\n",
                   eb.days, days, eb.mins, mins, eb.ticks, ticks );
        status = 1;
        goto cleanup_vol;
    }
    if ( adfReadEntryBlock( vol, file_sect, &eb ) != ADF_RC_OK ||
         eb.days != days || eb.mins != mins || eb.ticks != ticks )
    {
        log_error( "file date not set\n" );
        status = 1;
        goto cleanup_vol;
    }

cleanup_vol:
    adfVolUnMount( vol );

cleanup_dev:
    adfDevUnMount( dev );
    adfDevClose( dev );

cleanup_env:
    adfLibCleanUp();
    return status;
}
