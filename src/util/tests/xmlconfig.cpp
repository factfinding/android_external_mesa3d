/*
 * Copyright © 2020 Google LLC
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include <gtest/gtest.h>
#include <driconf.h>

#include "util/xmlconfig.h"
#include "util/os_misc.h"

class xmlconfig_test : public ::testing::Test {
protected:
   xmlconfig_test();
   ~xmlconfig_test();

   driOptionCache drirc_init(const char *driver, const char *drm,
                             const char *exec_name,
                             const char *app, int appver,
                             const char *engine, int enginever);

   driOptionCache options;
};

xmlconfig_test::xmlconfig_test()
{
   /* Unset variables from the envrionment to prevent user settings from
    * impacting the tests.
    */
   os_unset_option("glsl_zero_init");
   os_unset_option("always_have_depth_buffer");
   os_unset_option("opt");
   os_unset_option("vblank_mode");
   os_unset_option("not_present");
   os_unset_option("mesa_b_option");
   os_unset_option("mesa_s_option");
   os_unset_option("mest_test_unknown_option");
   os_unset_option("mest_drirc_option");

   options = {};
}

xmlconfig_test::~xmlconfig_test()
{
   driDestroyOptionInfo(&options);
}

/* wraps a DRI_CONF_OPT_* in the required xml bits */
#define DRI_CONF_TEST_OPT(x) x

TEST_F(xmlconfig_test, bools)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_GLSL_ZERO_INIT(false)
      DRI_CONF_ALWAYS_HAVE_DEPTH_BUFFER(true)
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(driQueryOptionb(&options, "glsl_zero_init"), false);
   EXPECT_EQ(driQueryOptionb(&options, "always_have_depth_buffer"), true);
}

TEST_F(xmlconfig_test, ints)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_I(opt, 2, 0, 999, "option")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(driQueryOptioni(&options, "opt"), 2);
}

TEST_F(xmlconfig_test, floats)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_F(opt, 2.0, 1.0, 2.0, "option")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(driQueryOptionf(&options, "opt"), 2.0);
}

TEST_F(xmlconfig_test, enums)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_VBLANK_MODE(DRI_CONF_VBLANK_DEF_INTERVAL_1)
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(driQueryOptioni(&options, "vblank_mode"), DRI_CONF_VBLANK_DEF_INTERVAL_1);
}

TEST_F(xmlconfig_test, enums_from_env)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_VBLANK_MODE(DRI_CONF_VBLANK_DEF_INTERVAL_1)
   };

   os_set_option("vblank_mode", "0", true);
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(0, driQueryOptioni(&options, "vblank_mode"));
}

TEST_F(xmlconfig_test, string)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_S(opt, value, "option")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_STREQ(driQueryOptionstr(&options, "opt"), "value");
}

TEST_F(xmlconfig_test, check_option)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_GLSL_ZERO_INIT(true)
      DRI_CONF_ALWAYS_HAVE_DEPTH_BUFFER(true)
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   EXPECT_EQ(driCheckOption(&options, "glsl_zero_init", DRI_BOOL), true);

   EXPECT_EQ(driCheckOption(&options, "glsl_zero_init", DRI_ENUM), false);
   EXPECT_EQ(driCheckOption(&options, "glsl_zero_init", DRI_INT), false);
   EXPECT_EQ(driCheckOption(&options, "glsl_zero_init", DRI_FLOAT), false);
   EXPECT_EQ(driCheckOption(&options, "glsl_zero_init", DRI_STRING), false);

   EXPECT_EQ(driCheckOption(&options, "not_present", DRI_BOOL), false);
}

TEST_F(xmlconfig_test, copy_cache)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_B(mesa_b_option, true, "description")
      DRI_CONF_OPT_S(mesa_s_option, value, "description")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   driOptionCache cache;

   /* This tries to parse user config files.  We've called our option
    * "mesa_test_option" so the test shouldn't end up with something from the
    * user's homedir/environment that would override us.
    */
   driParseConfigFiles(&cache, &options,
                       0, "driver", "drm", NULL,
                       NULL, 0,
                       NULL, 0);

   /* Can we inspect the cache? */
   EXPECT_EQ(driCheckOption(&cache, "mesa_b_option", DRI_BOOL), true);
   EXPECT_EQ(driCheckOption(&cache, "mesa_s_option", DRI_STRING), true);
   EXPECT_EQ(driCheckOption(&cache, "mesa_test_unknown_option", DRI_BOOL), false);

   /* Did the value get copied? */
   EXPECT_EQ(driQueryOptionb(&cache, "mesa_b_option"), true);
   EXPECT_STREQ(driQueryOptionstr(&cache, "mesa_s_option"), "value");

   driDestroyOptionCache(&cache);
}

driOptionCache
xmlconfig_test::drirc_init(const char *driver, const char *drm,
                           const char *exec_name,
                           const char *app, int appver,
                           const char *engine, int enginever)
{
   driInjectExecName(exec_name);

   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_I(mesa_drirc_option, 0, 0, 200, "description")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));

   driOptionCache cache;

   /* This should parse the "user" drirc files under ./tests/drirc_test/,
    * based on the setting of $HOME by meson.build.
    */
   driParseConfigFiles(&cache, &options,
                       0, driver, drm, NULL,
                       app, appver,
                       engine, enginever);

   return cache;
}

TEST_F(xmlconfig_test, drirc_app)
{
   driOptionCache cache = drirc_init("driver", "drm",
                                     "app1",
                                     NULL, 0,
                                     NULL, 0);
#if WITH_XMLCONFIG
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 1);
#else
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 0);
#endif
   driDestroyOptionCache(&cache);
}

TEST_F(xmlconfig_test, drirc_user_app)
{
   driOptionCache cache = drirc_init("driver", "drm",
                                     "app3",
                                     NULL, 0,
                                     NULL, 0);
#if WITH_XMLCONFIG
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 10);
#else
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 0);
#endif
   driDestroyOptionCache(&cache);
}

TEST_F(xmlconfig_test, drirc_env_override)
{
   os_set_option("mesa_drirc_option", "7", true);
   driOptionCache cache = drirc_init("driver", "drm",
                                     "app1",
                                     NULL, 0,
                                     NULL, 0);
   /* env var takes precedence over config files */
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 7);
   os_unset_option("mesa_drirc_option");
   driDestroyOptionCache(&cache);
}

#if WITH_XMLCONFIG
TEST_F(xmlconfig_test, drirc_app_versioned)
{
   driOptionCache cache = drirc_init("driver", "drm",
                                     NULL,
                                     "Versioned App Name", 1,
                                     NULL, 0);
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 3);
   driDestroyOptionCache(&cache);
}

TEST_F(xmlconfig_test, drirc_engine_versioned)
{
   driOptionCache cache = drirc_init("driver", "drm",
                                     NULL,
                                     "unknownapp", 0,
                                     "Versioned Engine Name", 1);
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 5);
   driDestroyOptionCache(&cache);
}

TEST_F(xmlconfig_test, drirc_exec_regexp)
{
   driOptionCache cache = drirc_init("driver", "drm",
                                     "app2v4",
                                     NULL, 0,
                                     NULL, 0);
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 7);
   driDestroyOptionCache(&cache);
}

TEST_F(xmlconfig_test, drirc_exec_override)
{
   os_set_option("MESA_DRICONF_EXECUTABLE_OVERRIDE", "app1", true);
   driOptionCache cache = drirc_init("driver", "drm",
                                     NULL,
                                     NULL, 0,
                                     NULL, 0);
   EXPECT_EQ(driQueryOptioni(&cache, "mesa_drirc_option"), 1);
   driDestroyOptionCache(&cache);
}
#endif

#include <map>
#include "util/waydroid_gpu_identity.h"

TEST_F(xmlconfig_test, waydroid_identity_override)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_S(force_gl_vendor, ARM, "vendor")
      DRI_CONF_OPT_S(force_gl_renderer, Mali-G77MC9, "renderer")
      DRI_CONF_OPT_I(unrelated_limit, 32, 0, 64, "limit")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));
   EXPECT_FALSE(driApplyWaydroidGpuIdentity(&options, ""));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "Mali-G77MC9");
   EXPECT_TRUE(driApplyWaydroidGpuIdentity(&options, "native"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "");
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "");
   EXPECT_TRUE(driApplyWaydroidGpuIdentity(&options, "adreno-750"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "Qualcomm");
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "Adreno (TM) 750");
   EXPECT_TRUE(driApplyWaydroidGpuIdentity(&options, "custom:Test Vendor|Test GPU"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "Test Vendor");
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "Test GPU");
   EXPECT_FALSE(driApplyWaydroidGpuIdentity(&options, "custom:Wrong|"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "Test Vendor");
   EXPECT_TRUE(driApplyWaydroidGpuIdentity(&options, "mali-g77"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "Mali-G77MC9");
   EXPECT_TRUE(driApplyWaydroidGpuIdentity(&options, "mali-g710"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "ARM");
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_renderer"), "Mali-G710");
   EXPECT_EQ(driQueryOptioni(&options, "unrelated_limit"), 32);
}

TEST_F(xmlconfig_test, waydroid_identity_requires_both_options)
{
   driOptionDescription driconf[] = {
      DRI_CONF_SECTION_MISCELLANEOUS
      DRI_CONF_OPT_S(force_gl_vendor, Original, "vendor")
   };
   driParseOptionInfo(&options, driconf, ARRAY_SIZE(driconf));
   EXPECT_FALSE(driApplyWaydroidGpuIdentity(&options, "mali-g77"));
   EXPECT_STREQ(driQueryOptionstr(&options, "force_gl_vendor"), "Original");
}

TEST(waydroid_gpu_identity, package_scope)
{
   char key[512];
   EXPECT_TRUE(waydroid_gpu_identity_key("com.game.test", key, sizeof(key)));
   EXPECT_STREQ(key, "persist.waydroid.gpu_identity.com.game.test");
   EXPECT_TRUE(waydroid_gpu_identity_key("com.game.test:worker", key, sizeof(key)));
   EXPECT_STREQ(key, "persist.waydroid.gpu_identity.com.game.test");
   EXPECT_TRUE(waydroid_gpu_identity_key("com.game.test2", key, sizeof(key)));
   EXPECT_STREQ(key, "persist.waydroid.gpu_identity.com.game.test2");
   for (auto name : {"", "surfaceflinger", "/bin/com.game.test", "com..game", "com.game.",
                     "com.game:", "com.*", "com.game;cmd", "com.1game", ".com.game"})
      EXPECT_FALSE(waydroid_gpu_identity_key(name, key, sizeof(key))) << name;
   EXPECT_FALSE(waydroid_gpu_identity_key(nullptr, key, sizeof(key)));
   EXPECT_FALSE(waydroid_gpu_identity_key("com.game.test", key, 8));
   std::string package = "com.example." + std::string(180, 'a');
   EXPECT_TRUE(waydroid_gpu_identity_key(package.c_str(), key, sizeof(key)));
   EXPECT_EQ(std::string(key), std::string(WAYDROID_GPU_IDENTITY_PREFIX) + package);
}

/* Properties for waydroid_gpu_identity_lookup(), like __system_property_get(). */
static std::map<std::string, std::string> fake_properties;

static int
fake_property_get(const char *name, char *value)
{
   auto found = fake_properties.find(name);
   std::string text = found == fake_properties.end() ? "" : found->second;
   snprintf(value, WAYDROID_GPU_IDENTITY_VALUE_SIZE, "%s", text.c_str());
   return text.size();
}

TEST(waydroid_gpu_identity, device_wide_default)
{
   char value[WAYDROID_GPU_IDENTITY_VALUE_SIZE];
   fake_properties = {};
   EXPECT_FALSE(waydroid_gpu_identity_lookup("com.game.test", fake_property_get, value));

   fake_properties = {{WAYDROID_GPU_IDENTITY_GLOBAL, "adreno-750"}};
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.game.test", fake_property_get, value));
   EXPECT_STREQ(value, "adreno-750");
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.game.test:worker", fake_property_get, value));
   EXPECT_STREQ(value, "adreno-750");
   /* Not for processes without a package, nor Android's own UI. */
   for (auto name : {"surfaceflinger", "system_server", "com.android.systemui", "com.android.launcher3",
                     "org.lineageos.trebuchet", "/system/bin/app_process64"})
      EXPECT_FALSE(waydroid_gpu_identity_lookup(name, fake_property_get, value)) << name;
   EXPECT_FALSE(waydroid_gpu_identity_lookup(nullptr, fake_property_get, value));
   EXPECT_TRUE(waydroid_gpu_identity_global_applies("com.androidx.game"));

   /* An app's own setting wins, "native" included; an empty one follows. */
   fake_properties[WAYDROID_GPU_IDENTITY_PREFIX "com.game.test"] = "custom:ARM|Mali-G710";
   fake_properties[WAYDROID_GPU_IDENTITY_PREFIX "com.game.native"] = "native";
   fake_properties[WAYDROID_GPU_IDENTITY_PREFIX "com.game.empty"] = "";
   fake_properties[WAYDROID_GPU_IDENTITY_PREFIX "com.android.chrome"] = "mali-g77";
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.game.test", fake_property_get, value));
   EXPECT_STREQ(value, "custom:ARM|Mali-G710");
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.game.native", fake_property_get, value));
   EXPECT_STREQ(value, "native");
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.game.empty", fake_property_get, value));
   EXPECT_STREQ(value, "adreno-750");
   EXPECT_TRUE(waydroid_gpu_identity_lookup("com.android.chrome", fake_property_get, value));
   EXPECT_STREQ(value, "mali-g77");
   fake_properties = {};
}

TEST(waydroid_gpu_identity, invalid_and_boundary_values)
{
   waydroid_gpu_identity identity;
   for (auto value : {"", "default", "unknown", "custom:|GPU", "custom:ARM|", "custom:ARM|A|B",
                      "custom: ARM|GPU", "custom:ARM |GPU", "custom:ARM| GPU", "custom:ARM|GPU ",
                      "custom:ARM|GPU\n", "custom:ARM|GPU\t", "custom:ARM|\x7f"})
      EXPECT_FALSE(waydroid_gpu_identity_parse(value, &identity)) << value;
   std::string value = "custom:A|" + std::string(82, 'R');
   EXPECT_EQ(value.size(), 91u);
   EXPECT_TRUE(waydroid_gpu_identity_parse(value.c_str(), &identity));
   EXPECT_FALSE(waydroid_gpu_identity_parse((value + "R").c_str(), &identity));
   EXPECT_FALSE(waydroid_gpu_identity_parse(nullptr, &identity));
}
