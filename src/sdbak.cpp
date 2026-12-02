// ============================================================================
//  SAUVEGARDE DE SECOURS SUR CARTE SD + DIAGNOSTIC NVS (issue #21, Cardputer-ADV lance par M5Launcher)
//  Symptome : apres extinction, tous les reglages et le calibrage sont perdus (retour a l'assistant).
//  Le code de sauvegarde (Preferences / NVS) marche sur Plus2, Grey, Core2, StickS3 : la NVS est donc
//  effacee ou illisible au demarrage sur cet appareil (piste : M5Launcher partage la meme NVS, et le core
//  Arduino efface toute la NVS si nvs_flash_init renvoie NO_FREE_PAGES). Sans appareil, cause non prouvee :
//   1) journal serie + ecran Input test : place NVS utilisee/libre et compteur de demarrages ("boots") ;
//   2) Cardputer : copie de toutes nos cles NVS dans /ad_arcade.cfg sur la carte SD (retour au menu,
//      fin de l'assistant) ; si la NVS est vide au demarrage, on la recharge depuis ce fichier.
// ============================================================================
#include "common.h"

namespace sdbak {
static int  s_boots = 0;        // compteur de demarrages lu dans la NVS (0 = NVS vide / effacee)
static bool s_restored = false;
static int  s_sd = -1;          // -1 pas encore essaye, 0 pas de carte, 1 carte montee
}

#if defined(AD_CARDPUTER) && !defined(ZTEST)
#include <SPI.h>
#include <SD.h>
#include <nvs.h>
#include <nvs_flash.h>

namespace sdbak {
static const char* FILE_NAME = "/ad_arcade.cfg";

// nos espaces de noms Preferences (les autres, ex. ceux de M5Launcher, ne sont ni copies ni restaures)
static bool ours(const char* ns) {
  static const char* const BASE[] = { "arcade", "ctrl", "tilt", "music", "pinball", "race", "daily", "stats", "siege",
    "zelda", "ember", "lander", "snake", "maze", "sky", "fish", "river", "ski", "invaders", "stack", "breakout",
    "flap", "chromedino", "space", "tetris", "dino", "slalom", "meteors", "flight", "keys" };
  size_t n = strlen(ns);
  for (const char* b : BASE) {
    size_t m = strlen(b);
    if (strncmp(ns, b, m) != 0) continue;
    if (n == m) return true;
    if (n == m + 1 && (ns[m] == 'E' || ns[m] == 'H')) return true;     // variantes de difficulte (dnsFor)
  }
  return false;
}

static bool mountSd() {
  if (s_sd >= 0) return s_sd == 1;
  SPI.begin(40, 39, 14, 12);                         // carte SD du Cardputer / ADV (l'ecran est sur un autre bus SPI)
  s_sd = SD.begin(12, SPI, 20000000) ? 1 : 0;
  return s_sd == 1;
}

void save() {
  if (!mountSd()) return;
  File f = SD.open("/ad_arcade.tmp", FILE_WRITE);
  if (!f) return;
  f.printf("ADARCADE 1 %s\n", AD_VERSION);
  nvs_iterator_t it = nullptr;
  esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, nullptr, NVS_TYPE_ANY, &it);
  int count = 0;
  while (e == ESP_OK && it) {
    nvs_entry_info_t info; nvs_entry_info(it, &info);
    if (ours(info.namespace_name)) {
      nvs_handle_t h;
      if (nvs_open(info.namespace_name, NVS_READONLY, &h) == ESP_OK) {
        long long v = 0; bool ok = true;
        switch (info.type) {
          case NVS_TYPE_U8:  { uint8_t  x; ok = nvs_get_u8 (h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_I8:  { int8_t   x; ok = nvs_get_i8 (h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_U16: { uint16_t x; ok = nvs_get_u16(h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_I16: { int16_t  x; ok = nvs_get_i16(h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_U32: { uint32_t x; ok = nvs_get_u32(h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_I32: { int32_t  x; ok = nvs_get_i32(h, info.key, &x) == ESP_OK; v = x; break; }
          case NVS_TYPE_I64: { int64_t  x; ok = nvs_get_i64(h, info.key, &x) == ESP_OK; v = x; break; }
          default: ok = false; break;                // nous n'ecrivons que des entiers / booleens
        }
        if (ok) { f.printf("%s %s %d %lld\n", info.namespace_name, info.key, (int)info.type, v); count++; }
        nvs_close(h);
      }
    }
    e = nvs_entry_next(&it);
  }
  if (it) nvs_release_iterator(it);
  f.close();
  SD.remove(FILE_NAME); SD.rename("/ad_arcade.tmp", FILE_NAME);     // remplacement en une fois : pas de fichier a moitie ecrit
  Serial.printf("[AD Arcade] SD backup: %d keys\n", count);
}

static void restore() {
  if (!mountSd() || !SD.exists(FILE_NAME)) return;
  File f = SD.open(FILE_NAME, FILE_READ);
  if (!f) return;
  char line[80]; int count = 0;
  if (f.readBytesUntil('\n', line, sizeof line - 1) <= 0 || strncmp(line, "ADARCADE 1", 10) != 0) { f.close(); return; }
  while (true) {
    int n = f.readBytesUntil('\n', line, sizeof line - 1);
    if (n <= 0) break;
    line[n] = 0;
    char ns[20], key[20]; int type; long long v;
    if (sscanf(line, "%19s %19s %d %lld", ns, key, &type, &v) != 4 || !ours(ns)) continue;
    nvs_handle_t h;
    if (nvs_open(ns, NVS_READWRITE, &h) != ESP_OK) continue;
    esp_err_t r = ESP_FAIL;
    switch (type) {
      case NVS_TYPE_U8:  r = nvs_set_u8 (h, key, (uint8_t)v);  break;
      case NVS_TYPE_I8:  r = nvs_set_i8 (h, key, (int8_t)v);   break;
      case NVS_TYPE_U16: r = nvs_set_u16(h, key, (uint16_t)v); break;
      case NVS_TYPE_I16: r = nvs_set_i16(h, key, (int16_t)v);  break;
      case NVS_TYPE_U32: r = nvs_set_u32(h, key, (uint32_t)v); break;
      case NVS_TYPE_I32: r = nvs_set_i32(h, key, (int32_t)v);  break;
      case NVS_TYPE_I64: r = nvs_set_i64(h, key, (int64_t)v);  break;
      default: break;
    }
    if (r == ESP_OK) { nvs_commit(h); count++; }
    nvs_close(h);
  }
  f.close();
  s_restored = count > 0;
  Serial.printf("[AD Arcade] SD restore: %d keys\n", count);
}
}  // namespace sdbak
#else
namespace sdbak { void save() {} static void restore() {} }
#endif

#ifndef ZTEST
#include <nvs.h>
#endif

namespace sdbak {
static void stats(int& used, int& total) {
  used = total = 0;
#ifndef ZTEST
  nvs_stats_t st;
  if (nvs_get_stats(nullptr, &st) == ESP_OK) { used = (int)st.used_entries; total = (int)st.total_entries; }
#endif
}

// a appeler dans setup() avant toute lecture des reglages
void boot() {
  { Preferences p; p.begin("arcade", true); s_boots = p.getInt("boots", 0); p.end(); }
  if (s_boots == 0) restore();                            // NVS vide : 1er demarrage ou NVS effacee -> carte SD si elle existe
  { Preferences p; p.begin("arcade", false); s_boots = p.getInt("boots", 0) + 1; p.putInt("boots", s_boots); p.end(); }
  int used, total; stats(used, total);
  Serial.printf("[AD Arcade] nvs used=%d/%d boots=%d sd=%d restored=%d\n", used, total, s_boots, s_sd, (int)s_restored);
}

// une ligne courte pour l'ecran Input test
void diag(char* b, size_t n) {
  int used, total; stats(used, total);
#ifdef ZTEST
  unsigned heap = 0;
#else
  unsigned heap = (unsigned)(ESP.getFreeHeap() / 1024);
#endif
  snprintf(b, n, "heap %uk nvs %d/%d #%d%s", heap, used, total, s_boots,
           s_restored ? " SD" : (s_sd == 1 ? " sd" : ""));
}
}  // namespace sdbak
