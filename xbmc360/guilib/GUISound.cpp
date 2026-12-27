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

#include "GUISound.h"

#include "ServiceBroker.h"
#include "application/ApplicationComponents.h"
#include "application/ApplicationVolumeHandling.h"
#ifndef TARGET_X360
#include "cores/AudioEngine/Engines/IDirectSoundRenderer.h"
#endif
#include "filesystem/File.h"
#include "settings/AdvancedSettings.h"
#include "settings/SettingsComponent.h"
#include "threads/SingleLock.h"
#include "utils/log.h"

#include "AudioContext.h"

typedef struct
{
  char chunk_id[4];
  long chunksize;
} WAVE_CHUNK;

typedef struct
{
  char riff[4];
  long filesize;
  char rifftype[4];
} WAVE_RIFFHEADER;

CGUISound::CGUISound(const std::string& strFile)
{
  m_strFile = strFile;
#ifdef TARGET_X360
  m_samples = NULL;
  m_size = 0;
#endif
  m_soundBuffer = NULL;
}

CGUISound::~CGUISound()
{
  FreeBuffer();
}

// \brief Loads a wav file by filename
bool CGUISound::Load()
{
  LPBYTE pbData=NULL;
  WAVEFORMATEX wfx;
  int size=0;
  if (!LoadWav(m_strFile, &wfx, &pbData, &size))
    return false;

#ifdef TARGET_X360
  FreeBuffer();
  IXAudio2* audio = g_audioContext.GetXAudio2Device();
  if (!audio || FAILED(audio->CreateSourceVoice(&m_soundBuffer, &wfx)))
  {
    delete[] pbData;
    return false;
  }
  m_samples = pbData;
  m_size = size;
  return true;
#else
  bool bReady=(CreateBuffer(&wfx, size) && FillBuffer(pbData, size));

  if (!bReady)
    FreeBuffer();

  delete[] pbData;

  return bReady;
#endif

}

bool CGUISound::LoadOnDemand()
{
  if (m_soundBuffer == NULL)
    return Load();
  return true;
}

#ifdef TARGET_X360
void CGUISound::Play()
{
  if (!m_soundBuffer)
    return;

  Stop();
  XAUDIO2_BUFFER buffer = {0};
  buffer.Flags = XAUDIO2_END_OF_STREAM;
  buffer.AudioBytes = m_size;
  buffer.pAudioData = m_samples;
  if (SUCCEEDED(m_soundBuffer->SubmitSourceBuffer(&buffer)))
    m_soundBuffer->Start(0);
}

bool CGUISound::IsPlaying()
{
  if (!m_soundBuffer)
    return false;
  XAUDIO2_VOICE_STATE state;
  m_soundBuffer->GetState(&state);
  return state.BuffersQueued != 0;
}

void CGUISound::Stop()
{
  if (m_soundBuffer)
  {
    m_soundBuffer->Stop(0);
    m_soundBuffer->FlushSourceBuffers();
  }
}

void CGUISound::SetVolume(float level)
{
  if (m_soundBuffer)
    m_soundBuffer->SetVolume(g_audioContext.MilliBelsToVolume(static_cast<long>((level - 1.0f) * 6000)));
}

void CGUISound::FreeBuffer()
{
  if (m_soundBuffer)
  {
    m_soundBuffer->DestroyVoice();
    m_soundBuffer = NULL;
  }
  SAFE_DELETE_ARRAY(m_samples);
}
#else
// \brief Starts playback of the sound
void CGUISound::Play()
{
  if (m_soundBuffer)
    m_soundBuffer->Play(0, 0, DSBPLAY_FROMSTART);
}

// \brief returns true if the sound is playing
bool CGUISound::IsPlaying()
{
  if (m_soundBuffer)
  {
    DWORD dwStatus;
    m_soundBuffer->GetStatus(&dwStatus);
    return (dwStatus & DSBSTATUS_PLAYING);
  }

  return false;
}

// \brief Stops playback if the sound
void CGUISound::Stop()
{
  if (m_soundBuffer)
  {
    m_soundBuffer->StopEx( 0, DSBSTOPEX_IMMEDIATE );

    while(IsPlaying()) {}
  }
}

// \brief Sets the volume of the sound
void CGUISound::SetVolume(float level)
{
  if (m_soundBuffer)
    m_soundBuffer->SetVolume(IDirectSoundRenderer::ConvertVolumeToDSVolume(level));
}

bool CGUISound::CreateBuffer(LPWAVEFORMATEX wfx, int iLength)
{
  //  Use a volume pair preset
  DSMIXBINVOLUMEPAIR vp[2] = { DSMIXBINVOLUMEPAIRS_DEFAULT_STEREO };

  //  Set up DSMIXBINS structure
  DSMIXBINS mixbins;
  mixbins.dwMixBinCount=2;
  mixbins.lpMixBinVolumePairs=vp;

  //  Set up DSBUFFERDESC structure
  DSBUFFERDESC dsbdesc;
  memset(&dsbdesc, 0, sizeof(DSBUFFERDESC));
  dsbdesc.dwSize=sizeof(DSBUFFERDESC);
  dsbdesc.dwFlags=0;
  dsbdesc.lpMixBins=&mixbins;
  dsbdesc.dwBufferBytes=iLength;
  dsbdesc.lpwfxFormat=wfx;

  LPDIRECTSOUND directSound=g_audioContext.GetDirectSoundDevice();
  if (!directSound)
    return false;

  //  Create buffer
  if (FAILED(directSound->CreateSoundBuffer(&dsbdesc, &m_soundBuffer, NULL)))
  {
    m_soundBuffer = NULL;
    CLog::Log(LOGERROR, __FUNCTION__" Creating sound buffer failed!");
    return false;
  }

  //  Make effects as loud as possible
  const CApplicationComponents &components = CServiceBroker::GetAppComponents();
  const boost::shared_ptr<const CApplicationVolumeHandling> appVolume = components.GetComponent<CApplicationVolumeHandling>();
  m_soundBuffer->SetVolume(IDirectSoundRenderer::ConvertVolumeToDSVolume(appVolume->GetVolumeRatio()));
  m_soundBuffer->SetHeadroom(0);

  // Set the default mixbins headroom to appropriate level as set in the settings file (to allow the maximum volume)
  for (DWORD i = 0; i < mixbins.dwMixBinCount;i++)
    directSound->SetMixBinHeadroom(i, DWORD(CServiceBroker::GetSettingsComponent()->GetAdvancedSettings()->m_audioHeadRoom / 6));

  return true;
}

bool CGUISound::FillBuffer(LPBYTE pbData, int iLength)
{
  if (!m_soundBuffer)
    return false;

  LPVOID lpvWrite;
  DWORD  dwLength;

  if (SUCCEEDED(m_soundBuffer->Lock(0, 0, &lpvWrite, &dwLength, NULL, NULL, DSBLOCK_ENTIREBUFFER)))
  {
    memcpy(lpvWrite, pbData, iLength);
    m_soundBuffer->Unlock(lpvWrite, dwLength, NULL, 0);
    return true;
  }

  CLog::Log(LOGERROR, __FUNCTION__" Filling sound buffer failed!");

  return false;
}

void CGUISound::FreeBuffer()
{
  if (IsPlaying())
    Stop();

  SAFE_RELEASE(m_soundBuffer);
}
#endif

bool CGUISound::LoadWav(const std::string& strFile, WAVEFORMATEX* wfx, LPBYTE* ppWavData, int* pDataSize)
{
  XFILE::CFile file;
  if (!file.Open(strFile))
    return false;

  // read header
  WAVE_RIFFHEADER riffh;
#ifdef TARGET_X360
  if (file.Read(&riffh, sizeof(riffh)) != sizeof(riffh))
    return false;
  riffh.filesize = _byteswap_ulong(riffh.filesize);
  // Some GUI sounds include the RIFF header in the declared size.
  if (riffh.filesize + 8LL > file.GetLength())
    riffh.filesize = static_cast<long>(file.GetLength() - 8);
  if (riffh.filesize < 4)
    return false;
  memset(wfx, 0, sizeof(*wfx));
#else
  file.Read(&riffh, sizeof(WAVE_RIFFHEADER));
#endif

  // file valid?
  if (strncmp(riffh.riff, "RIFF", 4)!=0 && strncmp(riffh.rifftype, "WAVE", 4)!=0)
  {
    file.Close();
    return false;
  }

  long offset=0;
  offset += sizeof(WAVE_RIFFHEADER);
  offset -= sizeof(WAVE_CHUNK);

  // parse chunks
  do
  {
    WAVE_CHUNK chunk;

    // always seeking to the start of a chunk
    file.Seek(offset + sizeof(WAVE_CHUNK), SEEK_SET);
#ifdef TARGET_X360
    if (file.Read(&chunk, sizeof(chunk)) != sizeof(chunk))
      return false;
    chunk.chunksize = _byteswap_ulong(chunk.chunksize);
    if (chunk.chunksize < 0 || offset + 8LL + chunk.chunksize > riffh.filesize)
      return false;
#else
    file.Read(&chunk, sizeof(WAVE_CHUNK));
#endif

    if (!strncmp(chunk.chunk_id, "fmt ", 4))
    { // format chunk
      memset(wfx, 0, sizeof(WAVEFORMATEX));
#ifdef TARGET_X360
      if (chunk.chunksize < 16 || file.Read(wfx, 16) != 16)
        return false;
      wfx->wFormatTag = _byteswap_ushort(wfx->wFormatTag);
      wfx->nChannels = _byteswap_ushort(wfx->nChannels);
      wfx->nSamplesPerSec = _byteswap_ulong(wfx->nSamplesPerSec);
      wfx->nAvgBytesPerSec = _byteswap_ulong(wfx->nAvgBytesPerSec);
      wfx->nBlockAlign = _byteswap_ushort(wfx->nBlockAlign);
      wfx->wBitsPerSample = _byteswap_ushort(wfx->wBitsPerSample);
#else
      file.Read(wfx, 16);
#endif
      // we only need 16 bytes of the fmt chunk
      if (chunk.chunksize-16>0)
        file.Seek(chunk.chunksize-16, SEEK_CUR);
    }
    else if (!strncmp(chunk.chunk_id, "data", 4))
    { // data chunk
#ifdef TARGET_X360
      if (wfx->wFormatTag != WAVE_FORMAT_PCM || !chunk.chunksize)
        return false;
      *ppWavData = new BYTE[chunk.chunksize];
      if (file.Read(*ppWavData, chunk.chunksize) != chunk.chunksize)
      {
        delete[] *ppWavData;
        return false;
      }
      if (wfx->wBitsPerSample == 16)
      {
        WORD* samples = reinterpret_cast<WORD*>(*ppWavData);
        for (int i = 0; i < chunk.chunksize / 2; ++i)
          samples[i] = _byteswap_ushort(samples[i]);
      }
      *pDataSize = chunk.chunksize;
      return true;
#else
      *ppWavData=new BYTE[chunk.chunksize+1];
      file.Read(*ppWavData, chunk.chunksize);
      *pDataSize=chunk.chunksize;

      if (chunk.chunksize & 1)
        offset++;
#endif
    }
    else
    { // other chunk - unused, just skip
      file.Seek(chunk.chunksize, SEEK_CUR);
    }

    offset+=(chunk.chunksize+sizeof(WAVE_CHUNK));

    if (offset & 1)
      offset++;

  } while (offset+(int)sizeof(WAVE_CHUNK) < riffh.filesize);

  file.Close();
  return (*ppWavData!=NULL);
}
