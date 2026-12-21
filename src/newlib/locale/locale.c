/* AI-assisted fragment of Newlib 1.8.2 locale.c, for GR8E69.
 * No setlocale implementation is included. The native table uses 0xff
 * for unavailable formatting fields, including under -fsigned-char. */
#include <locale.h>
#include <limits.h>
#include <reent.h>

static _CONST struct lconv lconv =
{
  ".", "", "", "", "", "", "", "", "", "",
  UCHAR_MAX, UCHAR_MAX, UCHAR_MAX, UCHAR_MAX,
  UCHAR_MAX, UCHAR_MAX, UCHAR_MAX, UCHAR_MAX,
};


struct lconv *
_DEFUN(_localeconv_r, (data),
      struct _reent *data)
{
  return (struct lconv *) &lconv;
}

struct lconv *
_DEFUN_VOID(localeconv)
{
  return _localeconv_r (_REENT);
}
