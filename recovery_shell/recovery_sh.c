/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

/* mksh's entry point is renamed to mksh_main inside libmksh_driver so that the
 * library can be linked into another executable. Supply the real main() for
 * the static recovery shell. */
int mksh_main(int argc, const char *argv[]);

int main(int argc, const char *argv[])
{
	return mksh_main(argc, argv);
}
