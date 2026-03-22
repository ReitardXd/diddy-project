#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Magic header written in plaintext before encrypted data.
   On unoil, we decrypt it and check it matches — wrong key = instant reject. */
#define OIL_MAGIC     "DIDDYOIL"
#define OIL_MAGIC_LEN 8

void show_loader() {
  /* BUG FIX: num_stages was 6 but array had 7 entries — "Finalizing vibe
   * check" never displayed. Fixed to 7. */
  const char *stages[] = {
      "Initializing Diddy",        "Loading party environment",
      "Applying baby oil physics", "Applying baby oil",
      "Fighting with 50 cent",     "Inviting mysterious guests",
      "Finalizing vibe check",
  };
  const int num_stages = 7;
  const int bar_width = 50;

  printf("Initializing Diddy...\n");
  usleep(400000);

  for (int s = 0; s < num_stages; s++) {
    int filled = (int)((float)(s + 1) / num_stages * bar_width);

    for (int f = 0; f <= filled; f++) {
      printf("\r%-30s [", stages[s]);
      for (int k = 0; k < f; k++)
        printf("\u2588");
      for (int k = f; k < bar_width; k++)
        printf("\u2591");
      printf("] %3d%%", f * 100 / bar_width);
      fflush(stdout);
      usleep(60000);
    }
    usleep(200000);
  }

  printf("\n\nDiddy is ready.\n");
}

/* Use /dev/urandom for cryptographically strong key generation */
static int generate_key(unsigned char *key, int len) {
  int fd = open("/dev/urandom", O_RDONLY);
  if (fd < 0) {
    /* Fallback to srand if /dev/urandom unavailable */
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    for (int i = 0; i < len; i++)
      key[i] = (unsigned char)(rand() & 0xFF);
    return 0;
  }
  read(fd, key, len);
  close(fd);
  return 1;
}

/* Simple djb2 checksum of the key — stored plaintext in file header
   so we can reject wrong keys before decrypting anything */
static unsigned long key_checksum(const unsigned char *key, int len) {
  unsigned long hash = 5381;
  for (int i = 0; i < len; i++)
    hash = ((hash << 5) + hash) + key[i];
  return hash;
}

/* Encrypt or decrypt a single file in-place.
   File layout after oiling:
     [OIL_MAGIC 8 bytes plaintext]
     [key checksum 16 hex chars plaintext]
     [XOR-encrypted original data] */
static void oil_file(const char *filename, int silent) {
  unsigned char key[32];
  int used_urandom = generate_key(key, 32);

  char key_hex[65];
  for (int i = 0; i < 32; i++)
    snprintf(key_hex + i * 2, 3, "%02X", key[i]);
  key_hex[64] = '\0';

  if (!silent) {
    const char *oil_stages[] = {
        "Uncapping the baby oil   ", "Warming it up            ",
        "Applying to file         ", "Rubbing it in deep       ",
        "File is fully oiled      ",
    };
    const int num_oil_stages = 5;
    const int bar_width = 40;

    printf("\n🫧  Diddy's Baby Oil Encryption™\n");
    printf("   File: %s\n", filename);
    if (used_urandom)
      printf("   🔒 Using /dev/urandom (cryptographic randomness)\n\n");
    else
      printf("   ⚠️  /dev/urandom unavailable, using fallback RNG\n\n");
    usleep(300000);

    for (int s = 0; s < num_oil_stages; s++) {
      int filled = (int)((float)(s + 1) / num_oil_stages * bar_width);
      for (int f = 0; f <= filled; f++) {
        printf("\r  %-26s [", oil_stages[s]);
        for (int k = 0; k < f; k++) printf("█");
        for (int k = f; k < bar_width; k++) printf("░");
        printf("] %3d%%", f * 100 / bar_width);
        fflush(stdout);
        usleep(30000);
      }
      usleep(150000);
    }
    printf("\n");
  }

  FILE *f = fopen(filename, "rb");
  if (!f) { perror("Could not open file"); return; }
  fseek(f, 0, SEEK_END);
  long fsize = ftell(f);
  rewind(f);
  if (fsize <= 0) { printf("❌  File is empty.\n"); fclose(f); return; }

  unsigned char *buf = malloc(fsize);
  if (!buf) { printf("❌  Out of memory.\n"); fclose(f); return; }
  fread(buf, 1, fsize, f);
  fclose(f);

  for (long i = 0; i < fsize; i++)
    buf[i] ^= key[i % 32];

  /* Write: magic + checksum + encrypted data */
  f = fopen(filename, "wb");
  if (!f) { perror("Could not write file"); free(buf); return; }

  unsigned long cksum = key_checksum(key, 32);
  char cksum_str[17];
  snprintf(cksum_str, sizeof(cksum_str), "%016lX", cksum);

  fwrite(OIL_MAGIC, 1, OIL_MAGIC_LEN, f);
  fwrite(cksum_str, 1, 16, f);
  fwrite(buf, 1, fsize, f);
  fclose(f);
  free(buf);

  if (!silent) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════════╗\n");
    printf("║           🔑  YOUR SECRET OIL KEY — SAVE THIS NOW  🔑               ║\n");
    printf("╠══════════════════════════════════════════════════════════════════════╣\n");
    printf("║  %s  ║\n", key_hex);
    printf("╠══════════════════════════════════════════════════════════════════════╣\n");
    printf("║  ⚠️   There is NO way to recover this key. If you lose it, your      ║\n");
    printf("║       file is GONE forever. Diddy takes no responsibility.           ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════╝\n");
    printf("\n✅  '%s' has been oiled. 🛢️\n\n", filename);
  }
}

void oil(const char *filename) { oil_file(filename, 0); }

/* Recursively encrypt every file in a directory */
static void oil_recursive(const char *dirpath) {
  DIR *dir = opendir(dirpath);
  if (!dir) { perror("Could not open directory"); return; }

  struct dirent *entry;
  char fullpath[1024];

  while ((entry = readdir(dir)) != NULL) {
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
      continue;

    snprintf(fullpath, sizeof(fullpath), "%s/%s", dirpath, entry->d_name);

    struct stat st;
    if (stat(fullpath, &st) != 0) continue;

    if (S_ISDIR(st.st_mode)) {
      oil_recursive(fullpath);
    } else if (S_ISREG(st.st_mode)) {
      printf("  🛢️  Oiling: %s\n", fullpath);
      oil_file(fullpath, 0);
    }
  }
  closedir(dir);
}

void oil_dir(const char *dirpath) {
  printf("\n🫧  Diddy's Recursive Baby Oil Encryption™\n");
  printf("   Directory: %s\n\n", dirpath);
  printf("⚠️   WARNING: Every file in this directory will be encrypted.\n");
  printf("    You will need the KEY printed for EACH file to restore them.\n\n");
  printf("    Are you sure? (yes/no): ");

  char confirm[8];
  if (!fgets(confirm, sizeof(confirm), stdin)) return;
  confirm[strcspn(confirm, "\n")] = '\0';

  if (strcmp(confirm, "yes") != 0) {
    printf("Aborted. Diddy respects consent.\n");
    return;
  }

  printf("\n");
  oil_recursive(dirpath);
  printf("\n✅  All files oiled. Save your keys! 🛢️\n\n");
}

void unoil(const char *filename, const char *key_hex) {
  if (strlen(key_hex) != 64) {
    printf("\n❌  Invalid key. Must be exactly 64 hex characters.\n");
    return;
  }

  unsigned char key[32];
  for (int i = 0; i < 32; i++) {
    unsigned int byte;
    if (sscanf(key_hex + i * 2, "%02X", &byte) != 1) {
      printf("\n❌  Invalid key format. The oil refuses to come off.\n");
      return;
    }
    key[i] = (unsigned char)byte;
  }

  FILE *f = fopen(filename, "rb");
  if (!f) { perror("Could not open file"); return; }
  fseek(f, 0, SEEK_END);
  long fsize = ftell(f);
  rewind(f);

  long header_len = OIL_MAGIC_LEN + 16;
  if (fsize <= header_len) {
    printf("\n❌  File is too small or not oiled.\n");
    fclose(f);
    return;
  }

  /* Check magic header */
  char magic[OIL_MAGIC_LEN + 1];
  fread(magic, 1, OIL_MAGIC_LEN, f);
  magic[OIL_MAGIC_LEN] = '\0';
  if (strcmp(magic, OIL_MAGIC) != 0) {
    printf("\n❌  This file doesn't look oiled. Missing Diddy signature.\n");
    fclose(f);
    return;
  }

  /* Check key checksum */
  char stored_cksum_str[17];
  fread(stored_cksum_str, 1, 16, f);
  stored_cksum_str[16] = '\0';

  unsigned long stored_cksum = strtoul(stored_cksum_str, NULL, 16);
  unsigned long our_cksum = key_checksum(key, 32);

  if (stored_cksum != our_cksum) {
    printf("\n❌  Wrong key. The oil won't budge.\n");
    fclose(f);
    return;
  }

  long datasize = fsize - header_len;
  unsigned char *buf = malloc(datasize);
  if (!buf) { printf("❌  Out of memory.\n"); fclose(f); return; }
  fread(buf, 1, datasize, f);
  fclose(f);

  for (long i = 0; i < datasize; i++)
    buf[i] ^= key[i % 32];

  f = fopen(filename, "wb");
  if (!f) { perror("Could not write file"); free(buf); return; }
  fwrite(buf, 1, datasize, f);
  fclose(f);
  free(buf);

  printf("\n🫧  Baby oil removed. '%s' has been de-oiled and restored. ✅\n\n", filename);
}

void show_height() {
  printf("Diddy is diddy meters tall (5 feet 10 inches tall)\n");
}

void show_bestfriend() { printf("Diddy's bestfriend is named Asana\n"); }

void add_guest(const char *name) {
  char path[512];
  const char *home = getenv("HOME");
  snprintf(path, sizeof(path), "%s/.diddy_guests", home ? home : ".");
  FILE *f = fopen(path, "a");
  if (!f) { perror("Could not open guest list"); return; }
  fprintf(f, "%s\n", name);
  fclose(f);
  printf("🎉 %s has been added to Diddy's party guest list!\n", name);
}

void list_guests() {
  char path[512];
  const char *home = getenv("HOME");
  snprintf(path, sizeof(path), "%s/.diddy_guests", home ? home : ".");
  FILE *f = fopen(path, "r");
 if (!f) {
    printf("No guests yet. Diddy's parties are empty... for now.\n");
    return;
  }
  printf("🕺 Guests Diddy invited to his parties:\n");
  char line[256];
  int count = 1;
  while (fgets(line, sizeof(line), f)) {
    line[strcspn(line, "\n")] = '\0';
    if (line[0]) printf("  %d. %s\n", count++, line);
  }
  fclose(f);
  if (count == 1) printf("  (none yet)\n");
}
void diddy_ascii() {
    printf("\033[35m"); // purple (change number if you want)

    FILE *f = fopen("diddy.txt", "r");
    char ch;
    while ((ch = fgetc(f)) != EOF)
        putchar(ch);
    fclose(f);

    printf("\033[0m"); // reset color
}

void diddy_quote() {
  char path[512];
  const char *home = getenv("HOME");
  snprintf(path, sizeof(path), "%s/.diddy_quotes.txt", home ? home : ".");

  FILE *f = fopen(path, "r");
  if (!f) {
    printf("❌  No quotes file found. Put your quotes in ~/.diddy_quotes.txt\n");
    return;
  }
  char lines[256][512];
  int count = 0;
  while (count < 256 && fgets(lines[count], sizeof(lines[count]), f)) {
    lines[count][strcspn(lines[count], "\n")] = '\0';
    if (lines[count][0]) count++;
  }
  fclose(f);

  if (count == 0) { printf("❌  Quotes file is empty.\n"); return; }

  srand((unsigned)time(NULL));
  printf("🎤  \"%s\"\n        — Diddy\n", lines[rand() % count]);
}

void show_help() {
  printf("Usage: diddy [OPTION]\n");
  printf("Options:\n");
  printf("  -quote                Print a random Diddy quote\n");
  printf("  -height               Show Diddy's height\n");
  printf("  -load                 Run diddy loading animation\n");
  printf("  -pic                  Prints a picture of diddy in ascii\n");
  printf("  -diddy-bestfriend     Show Diddy's bestfriend\n");
  printf("  -add-guest <name>     Add a guest to Diddy's party list\n");
  printf("  -list-guests          List all of Diddy's party guests\n");
  printf("  oil <file>            Apply baby oil (encrypt) a file\n");
  printf("  oil -r <dir>          Recursively oil all files in a directory\n");
  printf("  unoil <file> <key>    Remove baby oil (decrypt) a file\n");
  printf("  -h, --help            Show this help message\n");
}

int main(int argc, char *argv[]) {
  if (argc == 1) { show_loader(); return 0; }
    if (strcmp(argv[1], "-pic") == 0) {
    diddy_ascii();
  }
   else if (strcmp(argv[1], "-quote") == 0) {
    diddy_quote();
  } else if (strcmp(argv[1], "-diddy-bestfriend") == 0) {
    show_bestfriend();
  } else if (strcmp(argv[1], "-height") == 0) {
    show_height();
  } else if (strcmp(argv[1], "-load") == 0) {
    show_loader();
  } else if (strcmp(argv[1], "-add-guest") == 0) {
    if (argc < 3) { printf("Usage: diddy -add-guest <name>\n"); return 1; }
    add_guest(argv[2]);
  } else if (strcmp(argv[1], "-list-guests") == 0) {
    list_guests();
  } else if (strcmp(argv[1], "oil") == 0) {
    if (argc < 3) { printf("Usage: diddy oil [-r] <file|dir>\n"); return 1; }
    if (strcmp(argv[2], "-r") == 0) {
      if (argc < 4) { printf("Usage: diddy oil -r <directory>\n"); return 1; }
      oil_dir(argv[3]);
    } else {
      oil(argv[2]);
    }
  } else if (strcmp(argv[1], "unoil") == 0) {
    if (argc < 4) { printf("Usage: diddy unoil <file> <key>\n"); return 1; }
    unoil(argv[2], argv[3]);
  } else if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
    show_help();
  } else {
    printf("Unknown option: %s\n", argv[1]);
    printf("Try 'diddy --help' for more information.\n");
    return 1;
  }

  return 0;
}
