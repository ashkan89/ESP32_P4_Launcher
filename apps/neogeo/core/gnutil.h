/*
 * gnutil.h
 *
 */

#ifndef GNUTIL_H_
#define GNUTIL_H_

char *get_gngeo_dir(void);
void chomp(char *str);
char *my_fgets(char *s, int size, FILE *stream);
char *file_basename(char *filename);
int check_dir(char *dir_name);
void gn_set_error_msg(char *fmt,...);
const char *gn_error_msg(void);          /* the last gn_set_error_msg(), "" when none */
/* PAPP: where the files are (esp32_platform.c): with a USB drive and no SD card, on the drive */
const char *ng_rom_dir(void);            /* the game's folder, with a / at the end */
const char *ng_save_dir(void);           /* ".../save/" */
void ng_out_of_memory(void);             /* tells the user and ends the app */
void gn_strncat_dir(char *basedir,char *dir,size_t n);

#if defined (__AMIGA__)
#ifdef DATA_DIRECTORY
#undef DATA_DIRECTORY
#define DATA_DIRECTORY "/PROGDIR/data/"
#endif
#endif
#if defined (WII)
#define ROOTPATH "sd:/apps/gngeo/"
#elif defined (__AMIGA__)
#define ROOTPATH "/PROGDIR/data/"
#elif defined (EMBEDDED_FS)
#define ROOTPATH "/sd/roms/neogeo/"
#else
#define ROOTPATH ""
#endif


/* LOG generation */
#define GNGEO_LOG(...)
#define DEBUG_LOG printf
//#define GNGEO_LOG printf

#define GN_TRUE 1
#define GN_FALSE 0

/* TODO: redesign */
#define CHECK_ALLOC(a) {if (!a) {printf("Out of Memory\n");exit(1);}}

#define GNERROR_SIZE 1024
extern char gnerror[GNERROR_SIZE];



#endif /* GNUTIL_H_ */
