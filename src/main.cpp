#include <Arduino.h>
#include <SD.h>
//#include <FatFS.h>
#include <ff.h>
//#include <LittleFS.h>
#include <SDFS.h>
//#include <VFS.h>

char samplefile[2000000] PSRAM;
using namespace fatfs;
#define sleep_ms(ms) delay(ms)
const char *VolumeStr[FF_VOLUMES] = {"sd"};

void _DEBUG(const char *fmt, ...)
{
  char t[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(t, 256, fmt, args);
  Serial.println(t);
  va_end(args);
}
void plfio_showstat(void)
{
  Serial.printf("Chip model: %s\n", rp2040.getChipID());
  Serial.printf("Free heap: %d/%d\n", rp2040.getFreeHeap(), rp2040.getTotalHeap());
  Serial.printf("Free PSRAM: %d/%d\n", rp2040.getFreePSRAMHeap(), rp2040.getTotalPSRAMHeap());
}

void list_directory(const char *path)
{
  FRESULT fr;  // Result code
  FILINFO fno; // File information structure
  DIR dir;     // Directory object

  // Open the directory
  fr = f_opendir(&dir, path);
  if (fr != FR_OK)
  {
    Serial.printf("Failed to open directory %s: %d\n", path, fr);
    return;
  }

  Serial.printf("Contents of directory '%s':\n", path);

  while (1)
  {
    // Read a directory item
    fr = f_readdir(&dir, &fno);
    Serial.printf("f_readdir returned: %d\n", fr);
    if (fr != FR_OK || fno.fname[0] == 0)
      break; // Break on error or end of dir
    Serial.printf("Read entry: %s\n", fno.fname);
  }

  // Close the directory
  f_closedir(&dir);
  Serial.printf("%s: done\n", __FUNCTION__);
}

int pico2_initSD(void)
{
SPI1.setSCK(14);  // 14
SPI1.setMISO(12); // 12
SPI1.setMOSI(15); // 15
SPI1.setCS(13);
SPI1.begin();
#if 0
    if(!SD.begin(1, SPI)) {
        Serial.println("Card init failed");
        return -1;
    }
#endif
#if 0
  LittleFSConfig cfg;
  cfg.setAutoFormat(false);
  LittleFS.setConfig(cfg);
  LittleFS.begin();

  SDFSConfig c2;
  c2.setSPI(SPI);
  c2.setAutoFormat(false);
  SDFS.setConfig(c2);
  SDFS.begin();


  //VFS.map("/sd2", LittleFS);
  FatFSConfig c3;
  c3.setUseFTL(true); // Directly access flash memory
  c3.setDirEntries(256); // We need 256 root directory entries on a format()
  c3.setFATCopies(1); // Only 1 FAT to save 4K of space and extra writes
  c3.setAutoFormat(false);
  FatFS.setConfig(c3);
  FatFS.begin();
  VFS.root(FatFS);
  VFS.map("/", FatFS);
#endif
  SDFSConfig c2;
  c2.setSPI(SPI1);
  c2.setCSPin(13);
  c2.setAutoFormat(false);
  SDFS.setConfig(c2);
  if (!SDFS.begin())
  {
    Serial.printf("%s: SDFS.begin() failed!\n", __FUNCTION__);
    return -1;
  }
  
  Serial.println("reading files from SDFS:");
  fs::FSInfo fi;
  SDFS.info(fi);
  Serial.printf("Total space: %llu bytes\n", fi.totalBytes);
  Serial.printf("Used space: %llu bytes\n", fi.usedBytes);
  Serial.printf("Block size: %u bytes\n", fi.blockSize);
  Serial.printf("Page size: %u bytes\n", fi.pageSize);
  Serial.printf("Max open files: %u\n", fi.maxOpenFiles);
  Serial.printf("Max path length: %u bytes\n", fi.maxPathLength);
  Dir dir = SDFS.openDir("/");
  // or Dir dir = LittleFS.openDir("/data");
  while (dir.next())
  {
    Serial.print(dir.fileName());
    if (dir.fileSize())
    {
      File f = dir.openFile("r");
      Serial.println(f.size());
    }
  }

  Serial.printf("%s: sucessfully initialized SD card!\n", __FUNCTION__);
  return 0;
}

void setup()
{
  Serial.begin(115200);

  memset(samplefile, 0x55, sizeof(samplefile));
  int i = 8;
  while (i--)
  {
    Serial.printf("count down: %d\n", i);
    delay(1000);
  }
  plfio_showstat();
  memset(samplefile, 0x55, sizeof(samplefile));
  pico2_initSD();
  FATFS fileSystemSD;
  FRESULT fr = f_mount(&fileSystemSD, "sd:", 1);
  if (FR_OK != fr)
  {
    fflush(stdout);
    Serial.printf("f_mount error: (%d)\n", fr);
    return;
  }
  list_directory("/");
  sleep_ms(1000);
}

void loop()
{
  delay(5000);
}
