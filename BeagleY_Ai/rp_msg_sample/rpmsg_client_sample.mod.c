#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/elfnote-lto.h>
#include <linux/export-internal.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;
BUILD_LTO_INFO;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif


static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xe23b1e4d, "__register_rpmsg_driver" },
	{ 0x18ac7c4a, "_dev_info" },
	{ 0x167c5967, "print_hex_dump" },
	{ 0x634577c9, "rpmsg_send" },
	{ 0x78221a9, "_dev_err" },
	{ 0x899062a5, "devm_kmalloc" },
	{ 0xd5a60d3b, "unregister_rpmsg_driver" },
	{ 0x662db4be, "param_ops_int" },
	{ 0xd4621880, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("rpmsg:rpmsg-client-sample");
