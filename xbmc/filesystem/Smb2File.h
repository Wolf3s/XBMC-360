/*
 *      Copyright (C) 2005-2013 Team XBMC
 *      http://xbmc.org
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
 *  along with XBMC; see the file COPYING.  If not, see
 *  <http://www.gnu.org/licenses/>.
 *
 */

// FileSmb.h: interface for the CSmbFile class.

//

//////////////////////////////////////////////////////////////////////



#if !defined(AFX_FILESMB_H__2C4AB5BC_0742_458D_95EA_E9C77BA5663D__INCLUDED_)

#define AFX_FILESMB_H__2C4AB5BC_0742_458D_95EA_E9C77BA5663D__INCLUDED_


#if _MSC_VER > 1000

#pragma once

#endif // _MSC_VER > 1000

#include "IFile.h"
#include "URL.h"
#include "threads/SingleLock.h"

#include <string>

#include <boost/shared_ptr.hpp>

struct smb2_context;
struct smb2fh;

namespace XFILE
{
typedef boost::shared_ptr<smb2_context> SMB2Context;
SMB2Context ConnectSMBShare(const CURL& url, std::string& path, int* error = NULL);
}

namespace XFILE
{
class CSmbFile : public IFile
{
public:
  CSmbFile();
#ifndef TARGET_X360
  int OpenFile(const CURL &url, std::string& strAuth);
#endif
  virtual ~CSmbFile();
  virtual void Close();
  virtual int64_t Seek(int64_t iFilePosition, int iWhence = SEEK_SET);
  virtual ssize_t Read(void* lpBuf, size_t uiBufSize);
  virtual bool Open(const CURL& url);
  virtual bool Exists(const CURL& url);
  virtual int Stat(const CURL& url, struct __stat64* buffer);
  virtual int Stat(struct __stat64* buffer);
  virtual int64_t GetLength();
  virtual int64_t GetPosition();
  virtual ssize_t Write(const void* lpBuf, size_t uiBufSize);

  virtual bool OpenForWrite(const CURL& url, bool bOverWrite = false);
  virtual bool Delete(const CURL& url);
  virtual bool Rename(const CURL& url, const CURL& urlnew);
  //still has some problems with some iso's over smb://
  //virtual int  GetChunkSize() {return 1;}

protected:
  bool OpenFile(const CURL& url, int flags);
  SMB2Context m_context;
  smb2fh* m_file;
  int64_t m_fileSize;
};
}

#endif // !defined(AFX_FILESMB_H__2C4AB5BC_0742_458D_95EA_E9C77BA5663D__INCLUDED_)
