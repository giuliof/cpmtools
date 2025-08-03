/* #includes */ /*{{{C}}}*//*{{{*/
#include "config.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device.h"

#ifdef USE_DMALLOC
#include <dmalloc.h>
#endif
/*}}}*/

static size_t computeOffset(const struct Device *this, int track, int sector) {
  size_t offset = 0;

  if (this->geometry)
  {
    for (int c_track = 0; c_track < track; c_track++)
    {
      struct trackFmt *trackinfo = &this->geometry[c_track];
      offset += trackinfo->secLength * trackinfo->sectrk;
    }

    offset += this->geometry[track].secLength * sector;
  }

  return offset + this->offset;
}

/* Device_open           -- Open an image file                      */ /*{{{*/
const char *Device_open(struct Device *this, const char *filename, int mode, const char *deviceOpts)
{
  this->fd=open(filename,mode);
  this->opened=(this->fd==-1?0:1);
  return ((this->fd==-1)?strerror(errno):(const char*)0);
}
/*}}}*/
/* Device_setGeometry    -- Set disk geometry                       */ /*{{{*/
const char *Device_setGeometry(struct Device *this, int secLength, int sectrk, int tracks, off_t offset, const struct trackFmt *boottrkfmt, const char *libdskGeometry)
{
  this->tracks=tracks;
  this->offset=offset;
  this->geometry=malloc(sizeof(struct trackFmt)*tracks);
  // Preinitialize with default track geometry
  for (int track = 0; track < tracks; track++) {
    this->geometry[track].secLength = secLength;
    this->geometry[track].sectrk=sectrk;
  }
  // Override the boot tracks
  const struct trackFmt *tr = boottrkfmt;
  for (struct trackFmt *tl = this->geometry; tr->secLength != 0 && tr->sectrk != 0; tl++,tr++) {
    *tl=*tr;
  }
  return NULL;
}
/*}}}*/
/* Device_close          -- Close an image file                     */ /*{{{*/
const char *Device_close(struct Device *this)
{
  this->opened=0;
  free(this->geometry);
  return ((close(this->fd)==-1)?strerror(errno):(const char*)0);
}
/*}}}*/
/* Device_readSector     -- read a physical sector                  */ /*{{{*/
const char *Device_readSector(const struct Device *this, int track, int sector, char *buf)
{
  int res;

  assert(this);
  assert(sector>=0);
  assert(track>=0);
  assert(track<this->tracks);
  assert(buf);
  int secLength=this->geometry[track].secLength;
  assert(secLength>0);
  if (lseek(this->fd,computeOffset(this, track, sector),SEEK_SET)==-1) 
  {
    return strerror(errno);
  }
  if ((res=read(this->fd, buf, secLength)) != secLength) 
  {
    if (res==-1)
    {
      return strerror(errno);
    }
    else memset(buf+res,0,secLength-res); /* hit end of disk image */
  }
  return (const char*)0;
}
/*}}}*/
/* Device_writeSector    -- write physical sector                   */ /*{{{*/
const char *Device_writeSector(const struct Device *this, int track, int sector, const char *buf)
{
  assert(sector>=0);
  assert(track>=0);
  assert(track<this->tracks);
  int secLength=this->geometry[track].secLength;
  assert(secLength>0);
  if (lseek(this->fd,computeOffset(this, track, sector),SEEK_SET)==-1)
  {
    return strerror(errno);
  }
  if (write(this->fd, buf, secLength) == secLength) return (const char*)0;
  return strerror(errno);
}
/*}}}*/

void Device_getTrackGeometry(const struct Device *this, int track, int *secPerTrack, int *bytesPerSector)
{
  assert(track>=0);
  assert(track<this->tracks);

  *secPerTrack = 0;
  *bytesPerSector = 0;

  if (this->geometry) {
    struct trackFmt *fmt = &this->geometry[track];
    *secPerTrack = fmt->sectrk;
    *bytesPerSector = fmt->secLength;
  }
}