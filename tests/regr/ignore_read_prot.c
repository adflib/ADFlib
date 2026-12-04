#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "adflib.h"
#include "log.h"


int main(int argc, char *argv[])
{
    (void) argc, (void) argv;
    int status = 0;

    log_init( stderr, 1 );
    adfLibInit();

    struct AdfDevice * const dev =
        adfDevCreate( "dump", "ignore_read_prot.adf", 80, 2, 11 );
    if ( ! dev ) {
        log_error( "can't create device\n" );
        status = 1;
        goto cleanup_env;
    }

    if ( adfCreateFlop( dev, "prot", ADF_DOSFS_FFS ) != ADF_RC_OK ) {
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

    static unsigned char const data[3] = { 'r', 'p', 'x' };
    struct AdfFile * const fic = adfFileOpen( vol, "locked", ADF_FILE_MODE_WRITE );
    if ( ! fic ) {
        log_error( "can't create file\n" );
        status = 1;
        goto cleanup_vol;
    }
    adfFileWrite( fic, sizeof data, (unsigned char *) data );
    adfFileClose( fic );

    // protect the file against reading (FIBF_READ, active low)
    if ( adfSetEntryAccess( vol, vol->curDirPtr, "locked",
                            ADF_ACCMASK_R ) != ADF_RC_OK )
    {
        log_error( "can't set protection\n" );
        status = 1;
        goto cleanup_vol;
    }

    // a normal read must fail
    if ( adfFileOpen( vol, "locked", ADF_FILE_MODE_READ ) != NULL ) {
        log_error( "read protection not enforced\n" );
        status = 1;
        goto cleanup_vol;
    }

    // ...but succeed with ADF_FILE_MODE_IGNORE_PROTECTION
    struct AdfFile * const f2 =
        adfFileOpen( vol, "locked",
                     ADF_FILE_MODE_READ | ADF_FILE_MODE_IGNORE_PROTECTION );
    if ( ! f2 ) {
        log_error( "opening with IGNORE_PROTECTION failed\n" );
        status = 1;
        goto cleanup_vol;
    }
    unsigned char buf[ sizeof data ];
    if ( adfFileRead( f2, sizeof buf, buf ) != sizeof buf ||
         memcmp( buf, data, sizeof data ) != 0 )
    {
        log_error( "wrong data read with IGNORE_PROTECTION\n" );
        status = 1;
        goto cleanup_vol;
    }
    adfFileClose( f2 );

    // protection data is unchanged
    struct AdfEntryBlock eb;
    ADF_SECTNUM const sect =
        adfGetEntryBlockNum( vol, vol->curDirPtr, "locked" );
    if ( sect == -1 ||
         adfReadEntryBlock( vol, sect, &eb ) != ADF_RC_OK ||
         eb.access != ADF_ACCMASK_R )
    {
        log_error( "protection bits changed by IGNORE_PROTECTION\n" );
        status = 1;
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
