#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "adflib.h"
#include "log.h"


int main(int argc, char *argv[])
{
    (void) argc, (void) argv;
    int status = 0;

    log_init( stderr, 1 );
    adfLibInit();

    for ( unsigned cyls = 80; cyls <= 84; cyls++ ) {
        char devname[ 32 ];
        snprintf( devname, sizeof devname, "bootblock_ext_%u.adf", cyls );
        remove( devname );

        struct AdfDevice * const dev =
            adfDevCreate( "dump", devname, cyls, 2, 11 );
        if ( ! dev ) {
            log_error( "can't create device %s\n", devname );
            status = 1;
            goto cleanup_env;
        }
        unsigned rc = adfCreateFlop( dev, "ext", ADF_DOSFS_FFS );
        if ( rc != ADF_RC_OK ) {
            log_error( "can't create floppy (%u cyls)\n", cyls );
            status = 1;
            goto cleanup_dev;
        }

        /* reinstall the boot block on the volume and verify the root block
         * that gets written there */
        struct AdfVolume * const vol =
            adfVolMount( dev, 0, ADF_ACCESS_MODE_READWRITE );
        if ( ! vol ) {
            log_error( "cannot mount volume (%u cyls)\n", cyls );
            status = 1;
            goto cleanup_vol;
        }
        uint8_t bootcode[1024];
        if ( adfVolReadBlock( vol, 0, bootcode ) != ADF_RC_OK ||
             adfVolReadBlock( vol, 1, bootcode + ADF_LOGICAL_BLOCK_SIZE ) !=
                 ADF_RC_OK )
        {
            log_error( "cannot read bootblock (%u cyls)\n", cyls );
            status = 1;
            goto cleanup_vol;
        }
        ADF_RETCODE const irc = adfVolInstallBootBlock( vol, bootcode );
        if ( irc != ADF_RC_OK ) {
            log_error( "adfVolInstallBootBlock failed (%u cyls), rc=%d\n",
                       cyls, (int) irc );
            status = 1;
            goto cleanup_vol;
        }
        uint8_t boot2[1024];
        if ( adfVolReadBlock( vol, 0, boot2 ) != ADF_RC_OK ||
             adfVolReadBlock( vol, 1, boot2 + ADF_LOGICAL_BLOCK_SIZE ) != ADF_RC_OK )
        {
            log_error( "cannot re-read bootblock (%u cyls)\n", cyls );
            status = 1;
            goto cleanup_vol;
        }
        uint32_t root = ( (uint32_t) boot2[8] << 24 ) |
                        ( (uint32_t) boot2[9] << 16 ) |
                        ( (uint32_t) boot2[10] << 8 ) |
                        (uint32_t) boot2[11];
        if ( root != (uint32_t) vol->rootBlock ) {
            log_error( "bootblock rootBlock %u != volume rootBlock %d (%u cyls)\n",
                       root, vol->rootBlock, cyls );
            status = 1;
            goto cleanup_vol;
        }
        log_info( "cyls %u: boot rootBlock=%u, volume rootBlock=%d\n",
                  cyls, root, vol->rootBlock );
cleanup_vol:
        adfVolUnMount( vol );
cleanup_dev:
        adfDevClose( dev );
        remove( devname );
    }

cleanup_env:
    adfLibCleanUp();
    return status;
}
