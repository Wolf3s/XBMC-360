/*
 *      Copyright (C) 2005-2011 Team XBMC
 *      http://www.xbmc.org
 *
 *  This Program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This Program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with XBMC; see the file COPYING.  If not, write to
 *  the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.
 *  http://www.gnu.org/copyleft/gpl.html
 *
 */

#include "stat_utf8.h"
#include <sys/stat.h>

#ifdef TARGET_X360
#include <xtl.h>

static __time64_t ToUnixTime(const FILETIME& time)
{
  const __int64 ticks = (static_cast<__int64>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
  return ticks ? ticks / 10000000 - 11644473600LL : 0;
}
#endif

int stat64_utf8(const char* __file, struct stat64* __buf)
{
#ifdef TARGET_X360
  WIN32_FILE_ATTRIBUTE_DATA data;
  if (!GetFileAttributesEx(__file, GetFileExInfoStandard, &data))
    return -1;

  memset(__buf, 0, sizeof(*__buf));
  __buf->st_mode = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? _S_IFDIR : _S_IFREG;
  __buf->st_nlink = 1;
  __buf->st_size = (static_cast<__int64>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
  __buf->st_atime = ToUnixTime(data.ftLastAccessTime);
  __buf->st_mtime = ToUnixTime(data.ftLastWriteTime);
  __buf->st_ctime = ToUnixTime(data.ftCreationTime);
  return 0;
#else
  return _stat64(__file, __buf);
#endif
}

