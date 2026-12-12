/* SPDX-License-Identifier: MIT */
/* Per-application Android GPU identity policy (GL vendor/renderer, and the
 * Vulkan device in RADV), with a device-wide default for applications
 * without their own setting; independent of Android headers. */
#ifndef WAYDROID_GPU_IDENTITY_H
#define WAYDROID_GPU_IDENTITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define WAYDROID_GPU_IDENTITY_PREFIX "persist.waydroid.gpu_identity."
/* The device-wide identity, used when an app's own property is unset or
 * empty. "native" in an app's property keeps that app on the real GPU. */
#define WAYDROID_GPU_IDENTITY_GLOBAL "persist.waydroid.gpu_identity"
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

/* Whether the device-wide identity applies to an app process (`process`
 * has a package key). Android's own UI (com.android.*, org.lineageos.*) keeps
 * the real GPU unless it has its own setting: Skia and HWUI choose driver
 * workarounds by the GL renderer, and the system UI has no use for a phone
 * GPU's identity.
 */
static inline bool
waydroid_gpu_identity_global_applies(const char *process)
{
   static const char *const system_prefixes[] = {"com.android.", "org.lineageos."};
   char key[512];
   if (!waydroid_gpu_identity_key(process, key, sizeof(key)))
      return false;
   for (size_t i = 0; i < sizeof(system_prefixes) / sizeof(system_prefixes[0]); i++) {
      if (!strncmp(process, system_prefixes[i], strlen(system_prefixes[i])))
         return false;
   }
   return true;
}

/* The identity setting for `process`: its own property, else the device-wide
 * one. `get` reads a property like __system_property_get() into `value`
 * (at least WAYDROID_GPU_IDENTITY_VALUE_SIZE bytes) and returns its length.
 */
static inline bool
waydroid_gpu_identity_lookup(const char *process, int (*get)(const char *, char *), char *value)
{
   char key[512];
   if (!process || !waydroid_gpu_identity_key(process, key, sizeof(key)))
      return false;
   if (get(key, value) > 0)
      return true;
   return waydroid_gpu_identity_global_applies(process) && get(WAYDROID_GPU_IDENTITY_GLOBAL, value) > 0;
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
