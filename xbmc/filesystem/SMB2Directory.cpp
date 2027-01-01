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

/*
* know bugs:
* - when opening a server for the first time with ip adres and the second time
*   with server name, access to the server is denied.
* - when browsing entire network, user can't go back one step
*   share = smb://, user selects a workgroup, user selects a server.
*   doing ".." will go back to smb:// (entire network) and not to workgroup list.
*
* debugging is set to a max of 10 for release builds (see local.h)
*/

#include "system.h"

#include "SMB2Directory.h"
#include "guilib/LocalizeStrings.h"
#include "application/Application.h"
#include "FileItem.h"
#include "settings/AdvancedSettings.h"
#include "settings/SettingsComponent.h"
#include "utils/log.h"
#include "utils/URIUtils.h"
#include "utils/StringUtils.h"
#include "threads/SingleLock.h"
#include "PasswordManager.h"

#include <errno.h>
#include <libsmb2.h>

using namespace XFILE;

CSMBDirectory::CSMBDirectory(void)
{
}

CSMBDirectory::~CSMBDirectory(void)
{
}

bool CSMBDirectory::GetDirectory(const CURL& url, CFileItemList& items)
{
  std::string path;
  int error = 0;
  SMB2Context context = ConnectSMBShare(url, path, &error);
  if (!context)
  {
    if (error == -EACCES && (m_flags & DIR_FLAG_ALLOW_PROMPT))
      RequireAuthentication(url);
    return false;
  }

  smb2dir* directory = smb2_opendir(context.get(), path.c_str());
  if (!directory)
    return false;

  while (smb2dirent* entry = smb2_readdir(context.get(), directory))
  {
    const std::string name(entry->name);
    if (name == "." || name == ".." || name == "lost+found")
      continue;
    CFileItemPtr item(new CFileItem(name));
    item->m_bIsFolder = entry->st.smb2_type == SMB2_TYPE_DIRECTORY;
    std::string itemPath = URIUtils::AddFileToFolder(url.Get(), name);
    if (item->m_bIsFolder)
      URIUtils::AddSlashAtEnd(itemPath);
    else
      item->m_dwSize = entry->st.smb2_size;
    item->SetPath(itemPath);
    item->m_dateTime.SetFromUTCDateTime(static_cast<time_t>(entry->st.smb2_mtime));
    items.Add(item);
  }
  smb2_closedir(context.get(), directory);
  return true;
}

bool CSMBDirectory::Create(const CURL& url)
{
  std::string path;
  SMB2Context context = ConnectSMBShare(url, path);
  if (!context || path.empty())
    return false;
  const int status = smb2_mkdir(context.get(), path.c_str());
  return status == 0 || status == -EEXIST;
}

bool CSMBDirectory::Remove(const CURL& url)
{
  std::string path;
  SMB2Context context = ConnectSMBShare(url, path);
  if (!context || path.empty())
    return false;
  const int status = smb2_rmdir(context.get(), path.c_str());
  return status == 0 || status == -ENOENT;
}

bool CSMBDirectory::Exists(const CURL& url)
{
  struct __stat64 info;
  return CSmbFile().Stat(url, &info) == 0 && (info.st_mode & _S_IFDIR) != 0;
}