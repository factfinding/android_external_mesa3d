/* SPDX-License-Identifier: MIT */
/* Per-application Android GPU identity policy (GL vendor/renderer, and the
 * Vulkan device in RADV); independent of Android headers. */
#ifndef WAYDROID_GPU_IDENTITY_H
#define WAYDROID_GPU_IDENTITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define WAYDROID_GPU_IDENTITY_PREFIX "persist.waydroid.gpu_identity."
#define WAYDROID_GPU_IDENTITY_VALUE_SIZE 92

struct waydroid_gpu_identity {
   char vendor[WAYDROID_GPU_IDENTITY_VALUE_SIZE];
   char renderer[WAYDROID_GPU_IDENTITY_VALUE_SIZE];
};

/* Android app subprocesses (package:service) inherit the exact package key.
 * Do not match package prefixes, native executable paths or arbitrary names.
 */
static inline bool
waydroid_gpu_identity_key(const char *process, char *key, size_t size)
{
   if (!process)
      return false;
   size_t length = strcspn(process, ":");
   bool first = true, dot = false;
   for (size_t i = 0; i < length; i++) {
      unsigned char c = process[i];
      bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
      if (c == '.' && !first) {
         first = true;
         dot = true;
      } else if (letter || (!first && ((c >= '0' && c <= '9') || c == '_'))) {
         first = false;
      } else {
         return false;
      }
   }
   if (first || !dot || (process[length] == ':' && !process[length + 1]))
      return false;
   size_t prefix = strlen(WAYDROID_GPU_IDENTITY_PREFIX);
   if (length >= size || prefix >= size - length)
      return false;
   memcpy(key, WAYDROID_GPU_IDENTITY_PREFIX, prefix);
   memcpy(key + prefix, process, length);
   key[prefix + length] = '\0';
   return true;
}

/* A single property publishes vendor and renderer together. Empty/invalid
 * settings retain drirc defaults; native explicitly clears both overrides.
 */
static inline bool
waydroid_gpu_identity_parse(const char *value, struct waydroid_gpu_identity *out)
{
   if (!value || strlen(value) >= WAYDROID_GPU_IDENTITY_VALUE_SIZE)
      return false;
   const char *vendor, *renderer;
   size_t vendor_length;
   if (!strcmp(value, "native")) {
      vendor = renderer = "";
   } else if (!strcmp(value, "mali-g77")) {
      vendor = "ARM";
      renderer = "Mali-G77MC9";
   } else if (!strcmp(value, "mali-g710")) {
      vendor = "ARM";
      renderer = "Mali-G710";
   } else if (!strcmp(value, "adreno-750")) {
      vendor = "Qualcomm";
      renderer = "Adreno (TM) 750";
   } else if (!strncmp(value, "custom:", 7)) {
      vendor = value + 7;
      const char *separator = strchr(vendor, '|');
      if (!separator || separator == vendor || !separator[1] ||
          strchr(separator + 1, '|'))
         return false;
      renderer = separator + 1;
      for (const char *p = vendor; *p; p++) {
         if ((unsigned char)*p < 0x20 || (unsigned char)*p > 0x7e)
            return false;
      }
      vendor_length = separator - vendor;
      if (vendor[0] == ' ' || vendor[vendor_length - 1] == ' ' ||
          renderer[0] == ' ' || renderer[strlen(renderer) - 1] == ' ')
         return false;
      memcpy(out->vendor, vendor, vendor_length);
      out->vendor[vendor_length] = '\0';
      strcpy(out->renderer, renderer);
      return true;
   } else {
      return false;
   }
   strcpy(out->vendor, vendor);
   strcpy(out->renderer, renderer);
   return true;
}

#endif
