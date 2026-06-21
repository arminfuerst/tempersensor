/*
 * temperlib contains all functions for tempersensor that
 * can be tested automatically.
 * Additional infos (including a license notice) are at the end of this file.
 */

/*
 * setup based on input of:
 * https://stackoverflow.com/questions/65820/unit-testing-c-code
 * https://libcheck.github.io/check/doc/check_html/check_3.html
 */

#include <check.h>
#include <stdlib.h>
#include <string.h>
#include "../src/temperlib.h"

#define NELEMS(a) ((int)(sizeof(a) / sizeof((a)[0])))

START_TEST(extend_errormessage_someerror)
{
    char *fullerr = NULL;
    char testerr[10];

    strcpy(testerr, "Testerror");
    fullerr = extend_errormessage(testerr, 1);

    ck_assert_str_eq(testerr, "Testerror");
    ck_assert_str_eq(fullerr, "Testerror: Operation not permitted");
    free(fullerr);
}
END_TEST

START_TEST(extend_errormessage_noerror)
{
    char *fullerr = NULL;
    char testerr[10];

    strcpy(testerr, "Testerror");
    fullerr = extend_errormessage(testerr, 0);

    ck_assert_str_eq(testerr, "Testerror");
    ck_assert_str_eq(fullerr, "Testerror: Success");
    free(fullerr);
}
END_TEST

START_TEST(test_optionstring)
{
    char *os;

    static struct option temper_options[] =
    {
        {"calibration-in", required_argument, 0, 0},
        {"calibration-out", required_argument, 0, 1},
        {"conversion-method", required_argument, 0, 2},
        {"debug", no_argument, 0, 'd'},
        {"fahrenheit", no_argument, 0, 'f'},
        {"help", no_argument, 0, 'h'},
        {"precision", required_argument, 0, 'p'},
        {"report-in", required_argument, 0, 3},
        {"report-out", required_argument, 0, 4},
        {"version", no_argument, 0, 'V'}
    };

    os = option_string(temper_options);

    ck_assert_str_eq(os, "dfhp:V");
    free(os);
}
END_TEST

/*
 * calc_value / fahrenheit
 *
 * Portiert aus der frueher auskommentierten test_calc() in src/temperlib.c.
 * Alle Erwartungswerte wurden gegen die aktuelle calc_value-Implementierung
 * nachgerechnet. Die Vektoren sind tabellengetrieben und werden ueber
 * tcase_add_loop_test() abgearbeitet; _i indiziert die jeweilige Tabelle.
 *
 * Hinweis zu den Toleranzen: alle conversion_method-1-Werte sind exakte
 * Vielfache von 1/16 und damit als float exakt darstellbar; die
 * conversion_method-2-Werte (k/100) und die Fahrenheit-Umrechnung sind es
 * nicht, daher der Vergleich mit Toleranz statt auf Gleichheit.
 */

typedef struct
{
    unsigned char raw[8];
    int           startchar;
    float         expected;
} calc_vector;

/* conversion_method 1: Festkomma im Zweierkomplement, 4 Nachkommabits */
static const calc_vector cv_method1[] =
{
    { { 0x80, 0x04, 0x1a, 0x1a, 0x1a, 0x10, 0x00, 0x00 }, 4,  26.0625f },
    { { 0x80, 0x04, 0x14, 0x14, 0x14, 0xd0, 0x00, 0x00 }, 4,  20.8125f },
    { { 0x80, 0x04, 0x01, 0x01, 0x01, 0x60, 0x00, 0x00 }, 4,   1.3750f },
    { { 0x80, 0x04, 0x00, 0x00, 0x00, 0x60, 0x00, 0x00 }, 4,   0.3750f },
    { { 0x80, 0x04, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00 }, 4,   0.0625f },
    { { 0x80, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, 4,   0.0000f },
    { { 0x80, 0x04, 0x00, 0x00, 0xff, 0xf0, 0x00, 0x00 }, 4,  -0.0625f },
    { { 0x80, 0x04, 0xff, 0xff, 0xff, 0x40, 0x00, 0x00 }, 4,  -0.7500f },
    { { 0x80, 0x04, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00 }, 4,  -1.0000f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0xfe, 0xf0, 0x00, 0x00 }, 4,  -1.0625f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0xfe, 0x00, 0x00, 0x00 }, 4,  -2.0000f },
    { { 0x80, 0x04, 0xfd, 0xfd, 0xfd, 0xf0, 0x00, 0x00 }, 4,  -2.0625f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0x01, 0x00, 0x00, 0x00 }, 4,   1.0000f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0x00, 0x00, 0x00, 0x00 }, 4,   0.0000f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0xff, 0x00, 0x00, 0x00 }, 4,  -1.0000f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0xfe, 0x00, 0x00, 0x00 }, 4,  -2.0000f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0xfd, 0x00, 0x00, 0x00 }, 4,  -3.0000f },
    /* TEMPer V1.4: Sensorwert beginnt bei Offset 2 */
    { { 0x80, 0x02, 0x1a, 0x90, 0x65, 0x72, 0x46, 0x31 }, 2,  26.5625f }
};

/* conversion_method 1, anschliessend nach Fahrenheit umgerechnet */
static const calc_vector cv_fahrenheit[] =
{
    { { 0x80, 0x04, 0xee, 0xee, 0xee, 0x40, 0x00, 0x00 }, 4,   0.0500f },
    { { 0x80, 0x04, 0xee, 0xee, 0xee, 0x30, 0x00, 0x00 }, 4,  -0.0625f },
    { { 0x80, 0x04, 0xfe, 0xfe, 0x00, 0x00, 0x00, 0x00 }, 4,  32.0000f },
    { { 0x80, 0x04, 0x23, 0x23, 0x23, 0x90, 0x00, 0x00 }, 4,  96.0125f }
};

/* conversion_method 2: Zweierkomplement * 100 (z. B. 22.06 C = 2206) */
static const calc_vector cv_method2[] =
{
    { { 0x80, 0x04, 0x09, 0x66, 0x00, 0x00, 0x00, 0x00 }, 2,  24.0600f },
    { { 0x80, 0x04, 0xf6, 0x9a, 0x00, 0x00, 0x00, 0x00 }, 2, -24.0600f },
    { { 0x80, 0x04, 0x05, 0x90, 0x00, 0x00, 0x00, 0x00 }, 2,  14.2400f },
    { { 0x80, 0x04, 0xfa, 0x70, 0x00, 0x00, 0x00, 0x00 }, 2, -14.2400f }
};

/* conversion_method 1, ungueltige Messung -> Sentinel -999.0 */
static const calc_vector cv_invalid[] =
{
    { { 0x80, 0x04, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00 }, 4, -999.0f },
    { { 0x80, 0x04, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00 }, 2, -999.0f }
};

START_TEST(calc_value_method1)
{
    const calc_vector *t = &cv_method1[_i];
    ck_assert_float_eq_tol(calc_value(t->raw, t->startchar, 1), t->expected, 1e-3);
}
END_TEST

START_TEST(calc_value_fahrenheit)
{
    const calc_vector *t = &cv_fahrenheit[_i];
    ck_assert_float_eq_tol(fahrenheit(calc_value(t->raw, t->startchar, 1)),
                           t->expected, 1e-3);
}
END_TEST

START_TEST(calc_value_method2)
{
    const calc_vector *t = &cv_method2[_i];
    ck_assert_float_eq_tol(calc_value(t->raw, t->startchar, 2), t->expected, 1e-3);
}
END_TEST

START_TEST(calc_value_invalid)
{
    const calc_vector *t = &cv_invalid[_i];
    ck_assert_float_eq(calc_value(t->raw, t->startchar, 1), t->expected);
}
END_TEST

Suite *temperlib_suite(void)
{
    Suite *s;
    TCase *tc_core;
    TCase *tc_calc;

    s = suite_create("temperlib");

    tc_core = tcase_create("temperlib");
    tcase_add_test(tc_core, extend_errormessage_noerror);
    tcase_add_test(tc_core, extend_errormessage_someerror);
    tcase_add_test(tc_core, test_optionstring);
    suite_add_tcase(s, tc_core);

    tc_calc = tcase_create("calc_value");
    tcase_add_loop_test(tc_calc, calc_value_method1,    0, NELEMS(cv_method1));
    tcase_add_loop_test(tc_calc, calc_value_fahrenheit, 0, NELEMS(cv_fahrenheit));
    tcase_add_loop_test(tc_calc, calc_value_method2,    0, NELEMS(cv_method2));
    tcase_add_loop_test(tc_calc, calc_value_invalid,    0, NELEMS(cv_invalid));
    suite_add_tcase(s, tc_calc);

    return s;
}

int main(void)
{
    int number_failed;
    Suite *s;
    SRunner *sr;

    s = temperlib_suite();
    sr = srunner_create(s);

    /*srunner_run_all(sr, CK_NORMAL);*/
    srunner_run_all(sr, CK_VERBOSE);
    number_failed = srunner_ntests_failed(sr);
    srunner_free(sr);
    return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/*
 * tempersensor Copyright (C) 2020-2021 Armin Fuerst (armin@fuerst.priv.at)
 * tempersensor is a complete rewrite based on the ideas from
 * pcsensor.c which was written by Juan Carlos Perez (cray@isp-sl.com)
 * based on Temper.c by Robert Kavaler (kavaler@diva.com)
 *
 * This file is part of tempersensor.
 *
 * Tempersensor is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Tempersensor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with tempersensor.  If not, see <https://www.gnu.org/licenses/>.
 */
