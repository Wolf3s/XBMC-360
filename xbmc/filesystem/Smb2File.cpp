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

// FileSmb.cpp: implementation of the CSmbFile class.
//
//////////////////////////////////////////////////////////////////////

#include "Smb2File.h"
#include "PasswordManager.h"
#include "ServiceBroker.h"
#include "settings/AdvancedSettings.h"
#include "settings/SettingsComponent.h"
#include "utils/StringUtils.h"

#include <algorithm>
#include <errno.h>
#include <fcntl.h>
#include <libsmb2.h>
#include <smb2.h>

#ifdef _FCNTL_H_XBOX360_STUB
// The libmicrohttpd compatibility header omits these XDK open flags.
#define O_RDONLY 0x0000
#define O_CREAT  0x0100
#define O_TRUNC  _O_TRUNC
#endif

using namespace XFILE;

static std::string SharePath(const CURL& url)
{
  const std::string& file = url.GetFileName();
  const size_t slash = file.find('/');
  std::string path = slash == std::string::npos ? "" : file.substr(slash + 1);
  if (!path.empty() && path[path.size() - 1] == '/')
    path.erase(path.size() - 1);
  return path;
}

SMB2Context XFILE::ConnectSMBShare(const CURL& url, std::string& path, int* error)
{
  if (url.GetHostName().empty() || url.GetShareName().empty())
    return SMB2Context();

  CURL auth(url);
  CPasswordManager::GetInstance().AuthenticateURL(auth);
  std::string server = auth.GetHostName();
  if (auth.HasPort())
    server += StringUtils::Format(":%d", auth.GetPort());

  SMB2Context context(smb2_init_context(), smb2_destroy_context);
  if (!context)
    return SMB2Context();

  smb2_set_timeout(context.get(), CServiceBroker::GetSettingsComponent()->GetAdvancedSettings()->m_sambaclienttimeout);
  smb2_set_security_mode(context.get(), SMB2_NEGOTIATE_SIGNING_ENABLED);
  smb2_set_domain(context.get(), auth.GetDomain().empty() ? "workgroup" : auth.GetDomain().c_str());
  smb2_set_user(context.get(), auth.GetUserName().c_str());
  smb2_set_password(context.get(), auth.GetPassWord().c_str());
  const int result = smb2_connect_share(context.get(), server.c_str(), auth.GetShareName().c_str(), NULL);
  if (error)
    *error = result;
  if (result != 0)
    return SMB2Context();

  path = SharePath(auth);
  return context;
}

CSmbFile::CSmbFile() : m_file(NULL), m_fileSize(0)
{}

CSmbFile::~CSmbFile()
{
  Close();
}

bool CSmbFile::OpenFile(const CURL& url, int flags)
{
  Close();
  std::string path;
  m_context = ConnectSMBShare(url, path);
  if (m_context && !path.empty())
    m_file = smb2_open(m_context.get(), path.c_str(), flags | O_BINARY);

  if (!m_file || (m_fileSize = Seek(0, SEEK_END)) < 0 || Seek(0) < 0)
  {
    Close();
    return false;
  }
  return true;
}

bool CSmbFile::Open(const CURL& url)
{
  return OpenFile(url, O_RDONLY);
}

bool CSmbFile::OpenForWrite(const CURL& url, bool bOverWrite)
{
  return OpenFile(url, O_RDWR | O_CREAT | (bOverWrite ? O_TRUNC : 0));
}

void CSmbFile::Close()
{
  if (m_file)
    smb2_close(m_context.get(), m_file);
  m_file = NULL;
  m_fileSize = 0;
  m_context.reset();
}

int64_t CSmbFile::GetLength()
{
  return m_fileSize;
}

int64_t CSmbFile::GetPosition()
{
  return Seek(0, SEEK_CUR);
}

int64_t CSmbFile::Seek(int64_t position, int whence)
{
  if (!m_file)
    return -1;
  const int64_t offset = smb2_lseek(m_context.get(), m_file, position, whence, NULL);
  return offset < 0 ? -1 : offset;
}

ssize_t CSmbFile::Read(void* buffer, size_t size)
{
  if (!m_file)
    return -1;
  size = std::min<size_t>(size, smb2_get_max_read_size(m_context.get()));
  const int count = smb2_read(m_context.get(), m_file, static_cast<uint8_t*>(buffer), size);
  return count < 0 ? -1 : count;
}

ssize_t CSmbFile::Write(const void* buffer, size_t size)
{
  if (!m_file)
    return -1;
  size = std::min<size_t>(size, smb2_get_max_write_size(m_context.get()));
  const int count = smb2_write(m_context.get(), m_file, static_cast<const uint8_t*>(buffer), size);
  if (count < 0)
    return -1;
  m_fileSize = MAX(m_fileSize, GetPosition());
  return count;
}

static int CopyStat(const smb2_stat_64& info, struct __stat64* buffer)
{
  memset(buffer, 0, sizeof(*buffer));
  buffer->st_mode = info.smb2_type == SMB2_TYPE_DIRECTORY ? _S_IFDIR : _S_IFREG;
  buffer->st_size = info.smb2_size;
  buffer->st_mtime = info.smb2_mtime;
  buffer->st_atime = info.smb2_atime;
  buffer->st_ctime = info.smb2_ctime;
  return 0;
}

int CSmbFile::Stat(struct __stat64* buffer)
{
  smb2_stat_64 info;
  if (!m_file || smb2_fstat(m_context.get(), m_file, &info) != 0)
    return -1;
  return CopyStat(info, buffer);
}

int CSmbFile::Stat(const CURL& url, struct __stat64* buffer)
{
  std::string path;
  SMB2Context context = ConnectSMBShare(url, path);
  smb2_stat_64 info;
  if (!context || smb2_stat(context.get(), path.c_str(), &info) != 0)
    return -1;
  return CopyStat(info, buffer);
}

bool CSmbFile::Exists(const CURL& url)
{
  struct __stat64 info;
  return Stat(url, &info) == 0 && (info.st_mode & _S_IFREG) != 0;
}

bool CSmbFile::Delete(const CURL& url)
{
  std::string path;
  SMB2Context context = ConnectSMBShare(url, path);
  return context && !path.empty() && smb2_unlink(context.get(), path.c_str()) == 0;
}

bool CSmbFile::Rename(const CURL& url, const CURL& urlnew)
{
  if (url.GetHostName() != urlnew.GetHostName() || url.GetPort() != urlnew.GetPort() ||
      url.GetShareName() != urlnew.GetShareName())
    return false;

  std::string path;
  const std::string target = SharePath(urlnew);
  SMB2Context context = ConnectSMBShare(url, path);
  return context && !path.empty() && !target.empty() &&
         smb2_rename(context.get(), path.c_str(), target.c_str()) == 0;
}