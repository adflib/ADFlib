/*
 *  adf_file.h - file I/O
 *
 *  Copyright (C) 1997-2022 Laurent Clevy
 *                2023-2026 Tomasz Wolak
 *
 *  This file is part of ADFLib.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, see <https://www.gnu.org/licenses/>.
 *
 */

#ifndef ADF_FILE_H
#define ADF_FILE_H

#include "adf_blk.h"
#include "adf_vector.h"
#include "adf_vol.h"


/* ----- FILE ----- */

struct AdfFile {
    struct AdfVolume          *volume;
    struct AdfFileHeaderBlock *fileHdr;
    void                      *currentData;
    struct AdfFileExtBlock    *currentExt;

    unsigned     nDataBlock;  /* current data block number */
    ADF_SECTNUM  curDataPtr;  /* sector number of current data block;
                                 if == 0 -> data in the buffer (currentData) is
                                            invalid (eg. block not read correctly) */
    uint32_t     pos;

    unsigned     posInDataBlk;
    unsigned     posInExtBlk;

    bool         modeRead,
                 modeWrite;

    bool         currentDataBlockChanged;
};


typedef enum {
    ADF_FILE_MODE_READ      = 0x01,   /* 01 */
    ADF_FILE_MODE_WRITE     = 0x02,   /* 10 */
    //ADF_FILE_MODE_READWRITE = 0x03    /* 11 */

    /* adfFileOpen(): bypass the read protection (adfAccHasR) check when
       opening a file for reading. Useful for maintenance tools which
       need to process files regardless of the stored protection bits
       (eg. copying/unboxing whole volumes, integrity checks). The
       written protection information is not affected in any way. */
    ADF_FILE_MODE_IGNORE_PROTECTION = 0x10
} AdfFileMode;


/*****************************************************************************
 * Basic high-level adfFile API
 *****************************************************************************/

ADF_PREFIX struct AdfFile * adfFileOpen( struct AdfVolume * const  vol,
                                         const char * const        name,
                                         const AdfFileMode         mode );

ADF_PREFIX void adfFileClose( struct AdfFile * const  file );

ADF_PREFIX uint32_t adfFileRead( struct AdfFile * const  file,
                                 const uint32_t          n,
                                 uint8_t * const         buffer );

ADF_PREFIX uint32_t adfFileWrite( struct AdfFile * const  file,
                                  const uint32_t          n,
                                  const uint8_t * const   buffer );

static inline uint32_t adfFileGetPos( const struct AdfFile * const  file ) {
    return file->pos;
}

static inline uint32_t adfFileGetSize( const struct AdfFile * const  file ) {
    return file->fileHdr->byteSize;
}

static inline bool adfFileAtEOF( const struct AdfFile * const  file ) {
    return ( file->pos == file->fileHdr->byteSize );
}

ADF_PREFIX ADF_RETCODE adfFileSeek( struct AdfFile * const file,
                                    const uint32_t         pos );

static inline ADF_RETCODE adfFileSeekStart( struct AdfFile * const  file ) {
    return adfFileSeek( file, 0 );
}

static inline ADF_RETCODE adfFileSeekEOF( struct AdfFile * const  file ) {
    return adfFileSeek( file, adfFileGetSize( file ) );
}

ADF_PREFIX ADF_RETCODE adfFileTruncate( struct AdfFile * const  file,
                                        const uint32_t          fileSizeNew );

ADF_PREFIX ADF_RETCODE adfFileFlush( struct AdfFile * const  file );


/*****************************************************************************
 * Low-level API
 *****************************************************************************/

ADF_PREFIX ADF_RETCODE adfFileReadExtBlockN(
    const struct AdfFile * const    file,
    const int32_t                   extBlock,
    struct AdfFileExtBlock * const  fext );

ADF_PREFIX ADF_RETCODE adfFileTruncateGetBlocksToRemove(
    const struct AdfFile * const     file,
    const uint32_t                   fileSizeNew,
    struct AdfVectorSectors * const  blocksToRemove );

#endif  /* ADF_FILE_H */
