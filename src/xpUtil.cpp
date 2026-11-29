#include <cerrno>
#include <clocale>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
using namespace std;

#include <unistd.h>
extern char **environ;

#include "config.h"

#ifdef HAVE_ICONV
# include <iconv.h>
# ifdef HAVE_LIBCHARSET
#  include <localcharset.h>
# else
#  ifdef HAVE_LANGINFO_H
#   include <langinfo.h>
#  else
#   define NO_ICONV
#  endif
# endif
#else
# define NO_ICONV
#endif

#include "Options.h"
#include "OrbitMath.h"
#include "SceneValidation.h"
#include "xpUtil.h"

void 
xpExit(const string &message, const char *file, const int line)
{
    if (SceneValidation::active()) SceneValidation::parserError(message);
    cerr << "Error: " << message;
    cerr << "Exiting from " << file << " at line " << line << endl;

#if 0
    // force a segfault
    const char *const ptr = NULL;
    cout << ptr[5000] << endl;
    cout.flush();
#endif

    exit(EXIT_FAILURE);
}

bool
readArcThickness(const char *text, int &thickness)
{
    // Keep the legacy integer-prefix syntax used by the CLI and annotation
    // files. strtol saturates on overflow, unlike scanf's int conversion.
    if (text == NULL) return false;
    char *end = NULL;
    const long value = strtol(text, &end, 10);
    if (end == text || value < 1) return false;
    thickness = value > MAX_ARC_THICKNESS
        ? MAX_ARC_THICKNESS : static_cast<int>(value);
    return true;
}

RecordStatus
readBoundedRecord(istream &input, char *line, size_t size,
                  const string &path, size_t &number)
{
    if (input.getline(line, size))
    {
        ++number;
        return RecordStatus::Valid;
    }
    if (input.eof() || input.bad()) return RecordStatus::End;
    input.clear();
    input.ignore(numeric_limits<streamsize>::max(), '\n');
    xpWarn(path + ":" + to_string(++number) + ": ignoring an overlong record.\n",
           __FILE__, __LINE__);
    return RecordStatus::Invalid;
}

bool
nextAnnotationRecord(istream &input, char *line, size_t size,
                     const string &path, size_t &number)
{
    RecordStatus status;
    do { status = readBoundedRecord(input, line, size, path, number); }
    while (status == RecordStatus::Invalid);
    return status == RecordStatus::Valid;
}

void 
xpWarn(const string &message, const char *file, const int line)
{
    if (SceneValidation::active())
    {
        SceneValidation::parserWarning(message);
        return;
    }
    Options *options = Options::getInstance();
    if (options->Verbosity() >= 0) 
    {
        cerr << "Warning: " << message;
        if (options->Verbosity() > 0) 
            cerr << "In " << file << " at line " << line << endl << endl;
        cerr.flush();
    }
}

void 
xpMsg(const string &message, const char *file, const int line)
{
    if (SceneValidation::active()) return;
    Options *options = Options::getInstance();
    if (options->Verbosity() > 0) 
    {
        cout << message;
        cout.flush();
    }
}

void
removeFromEnvironment(const char *name)
{
#ifdef HAVE_UNSETENV
    unsetenv(name);
#else
    string badname = name;
    badname += "=";

    // I found this useful code on groups.google.com.  It's based on
    // sudo's code, where the environment is cleaned up before
    // executing anything.
    char **cur, **move;
    for (cur = environ; *cur; cur++) {
        if (strncmp(*cur, badname.c_str(), badname.length()) == 0)
        {
            /* Found variable; move subsequent variables over it */
            for (move = cur; *move; move++)
                *move = *(move + 1);
            cur--;
        }
    }

#endif
}

ScopedTimeZone::ScopedTimeZone(const char *zone)
    : hadPrevious_(false), changed_(false)
{
    if (zone == NULL) return;
    const char *current = getenv("TZ");
    hadPrevious_ = current != NULL;
    if (hadPrevious_) previous_ = current;
    changed_ = (setenv("TZ", zone, 1) == 0);
    if (changed_) tzset();
}

ScopedTimeZone::~ScopedTimeZone()
{
    if (!changed_) return;
    if (hadPrevious_) setenv("TZ", previous_.c_str(), 1);
    else removeFromEnvironment("TZ");
    tzset();
}


void
unlinkFile(const char *name)
{
    if (unlink(name) == -1)
    {
        ostringstream errStr;
        errStr << "Can't remove " << name << "\n";
        xpWarn(errStr.str(), __FILE__, __LINE__);
    }
}

void
cross(const double a[3], const double b[3], double c[3])
{
    c[0] = a[1]*b[2] - b[1]*a[2];
    c[1] = a[2]*b[0] - b[2]*a[0];
    c[2] = a[0]*b[1] - b[0]*a[1];
}

double 
dot(const double A0, const double A1, const double A2, 
    const double B0, const double B1, const double B2)
{
    return(A0 * B0 + A1 * B1 + A2 * B2);
}

double 
ndot(const double A0, const double A1, const double A2, 
     const double B0, const double B1, const double B2)
{
    const double len_a = dot(A0, A1, A2, A0, A1, A2);
    const double len_b = dot(B0, B1, B2, B0, B1, B2);
    return(dot(A0, A1, A2, B0, B1, B2) / sqrt(len_a * len_b));
}

double 
dot(const double a[3], const double b[3])
{
    return(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]);
}

double
ndot(const double a[3], const double b[3])
{
    const double len_a = dot(a, a);
    const double len_b = dot(b, b);
    return(dot(a, b) / sqrt(len_a * len_b));
}

double
normalize(double a[3])
{
    return normalizeVector(a);
}

void
invertMatrix(const double in[3][3], double out[3][3])
{
    double a1 = in[0][0];
    double a2 = in[0][1];
    double a3 = in[0][2];

    double b1 = in[1][0];
    double b2 = in[1][1];
    double b3 = in[1][2];

    double c1 = in[2][0];
    double c2 = in[2][1];
    double c3 = in[2][2];

    double det = (a1*(b2*c3 - b3*c2) + a2*(b3*c1 - b1*c3) 
                  + a3*(b1*c2 - b2*c1));

    out[0][0] = (b2*c3 - b3*c2)/det;
    out[0][1] = (a3*c2 - a2*c3)/det;
    out[0][2] = (a2*b3 - a3*b2)/det;

    out[1][0] = (b3*c1 - b1*c3)/det;
    out[1][1] = (a1*c3 - a3*c1)/det;
    out[1][2] = (a3*b1 - a1*b3)/det;

    out[2][0] = (b1*c2 - b2*c1)/det;
    out[2][1] = (a2*c1 - a1*c2)/det;
    out[2][2] = (a1*b2 - a2*b1)/det;
#if 0
    printf("in:\n");
    for (int i = 0; i < 3; i++)
    {
        printf("[%14.8e, %14.8e, %14.8e],\n", in[i][0], in[i][1], 
               in[i][2]);
    }
    
    printf("det = %14.8e\n", det);

    printf("out:\n");
    for (int i = 0; i < 3; i++)
    {
        printf("[%14.8e, %14.8e, %14.8e],\n", out[i][0], out[i][1], 
               out[i][2]);
    }

    printf("product:\n");
    double prod[3][3];
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++) 
        {
            prod[i][j] = 0;
            for (int ii = 0; ii < 3; ii++)
                prod[i][j] += in[i][ii] * out[ii][j];
        }
        printf("[%14.8e, %14.8e, %14.8e],\n", prod[i][0], prod[i][1], 
               prod[i][2]);
    }

#endif    

}

void
RADecToXYZ(double RA, double Dec, double &X, double &Y, double &Z)
{
    RA *= 15;
    
    X = FAR_DISTANCE * cos(Dec) * cos(RA);
    Y = FAR_DISTANCE * cos(Dec) * sin(RA);
    Z = FAR_DISTANCE * sin(Dec);
}

void
fromJulian(double jd, int &year, int &month, int &day, 
                int &hour, int &min, double &sec)
{
    jd += 0.5;
    int Z = (int) jd;
    double F = jd - Z;
    
    int A = Z;
    if (Z >= 2291161)
    {
        int alpha = (int) ((Z - 1867216.25)/36524.25);
        A = Z + 1 + alpha - alpha/4;
    }

    int B = A + 1524;
    int C = (int) floor((B - 122.1) / 365.25);
    int D = (int) floor(365.25 * C);
    int E = (int) floor((B - D)/30.6001);

    double dday = B - D - (int) floor(30.6001 * E) + F;

    day = (int) floor(dday);

    month = E - 13;
    if (E < 14) month = E - 1;

    year = C - 4715;
    if (month > 2) year--;

    double dhour = 24 * (dday - day);
    hour = (int) floor(dhour);

    double dmin = 60 * (dhour - hour);
    min = (int) floor(dmin);
    sec = 60 * (dmin - min);
}

string
fromJulian(double date)
{
    char timeString[16];
    int year, month, day, hour, min;
    double sec;
    
    fromJulian(date, year, month, day, hour, min, sec);
    snprintf(timeString, 16, 
             "%4.4d%2.2d%2.2d.%2.2d%2.2d%2.2d",
             year, month, day, 
             hour, min, (int) floor(sec));

    return(string(timeString));
}

double toJulian(time_t tv_sec) {
    double jul_utc = toJulian(gmtime((time_t *) &tv_sec)->tm_year + 1900,
                              gmtime((time_t *) &tv_sec)->tm_mon + 1,
                              gmtime((time_t *) &tv_sec)->tm_mday,
                              gmtime((time_t *) &tv_sec)->tm_hour,
                              gmtime((time_t *) &tv_sec)->tm_min,
                              gmtime((time_t *) &tv_sec)->tm_sec);
    return jul_utc;
}

time_t
get_tv_sec(double jd)
{
    int year, month, day, hour, min;
    double sec;
    fromJulian(jd, year, month, day, hour, min, sec);

    tm tm_struct = { (int) floor(sec + 0.5), min, hour, day,
                    month - 1, year - 1900, 0, 0, -1 };

#ifdef HAVE_TIMEGM
    time_t returnval = timegm(&tm_struct);
#else
    ScopedTimeZone timezone("UTC");
    time_t returnval = mktime(&tm_struct);
#endif
    return(returnval);
}

bool
parseRenderDate(const string &date, double &julianDay)
{
    const size_t dot = date.find('.');
    const size_t end = dot == string::npos ? date.size() : dot;
    const size_t first = !date.empty() && date[0] == '-' ? 1 : 0;
    if (end != first + 8) return false;
    if (dot != string::npos && (date.size() == dot + 1 || date.size() - dot - 1 > 6))
        return false;
    for (size_t i = first; i < date.size(); ++i)
        if (i != dot && (date[i] < '0' || date[i] > '9')) return false;
    const int year = atoi(date.substr(0, first + 4).c_str());
    const int month = atoi(date.substr(first + 4, 2).c_str());
    const int day = atoi(date.substr(first + 6, 2).c_str());
    const int time = dot == string::npos ? 0 : atoi(date.c_str() + dot + 1);
    const int hour = time / 10000, minute = time / 100 % 100, second = time % 100;
    if (month < 1 || month > 12 || hour > 23 || minute > 59 || second > 59)
        return false;
    const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    const bool leap = year % 4 == 0 &&
        (year < 1582 || year % 100 != 0 || year % 400 == 0);
    if (day < 1 || day > days[month - 1] + (month == 2 && leap)) return false;
    julianDay = toJulian(year, month, day, hour, minute, second);
    return true;
}

double 
toJulian(int year, int month, int day, int hour, int min, int sec)
{
    // Gregorian calendar (after 1582 Oct 15)
    const bool gregorian = (year > 1582 
                            || (year == 1582 && month > 10)
                            || (year == 1582 && month == 10 && day >= 15));

    if(month < 3) 
    {
        year -= 1;
        month += 12;
    }      
  
    int a = year/100;
    int b = 0;
    if (gregorian) b = 2 - a + a/4;

    int c = (int) floor(365.25 * (year + 4716));
    int d = (int) floor(30.6001 * (month + 1));
    double e = day + ((sec/60. + min) / 60. + hour) / 24.;

    double jd = b + c + d + e - 1524.5;

    return(jd);
}

double
deltaETpre1838(const double jd)
{
    // From McCarthy & Babcock (1986)
    const double j1800 = 2378496.5;
    const double t = (jd - j1800)/36525;
    const double delT = 5.156 + 13.3066 * (t - 0.19) * (t - 0.19);

    return(delT);
}

double
deltaETpre1972(const double jd)
{
    // Valid from 1825 to 2000, Montenbruck & Pfelger (2000), p 188
    const double T = (jd - 2451545)/36525;
    const int i = (int) floor(T/0.25);

    const double c[7][4] = {
        { 10.4, -80.8,  413.9,  -572.3 },
        {  6.6,  46.3, -358.4,    18.8 },
        { -3.9, -10.8, -166.2,   867.4 },
        { -2.6, 114.1,  327.5, -1467.4 },
        { 24.2,  -6.3,   -8.2,   483.4 },
        { 29.3,  32.5,   -3.8,   550.7 },
        { 45.3, 130.5, -570.5,  1516.7 }
    };

    double t = T - i * 0.25;

    int ii = i + 7;
    if (ii < 0) 
    {
        t = 0;
        ii = 0;
    }
    else if (ii > 6) 
    {
        ii = 6;
        t = 0.25;
    }

    const double delT = c[ii][0] + t * (c[ii][1] 
                                        + t * (c[ii][2] 
                                               + t * c[ii][3]));
    return delT;
}

double
deltaETpost1972(const double jd)
{
    // based on JPL's leap seconds kernel file
    const double delta_t_a = 32.184;
    const double k = 1.657e-3;
    const double eb = 1.671e-2;
    const double m0 = 6.239996;
    const double m1 = 1.99096871e-7;

    // leap seconds
    int delta_at = 9;
    if (jd >= toJulian(1972, 1, 1, 0, 0, 0)) delta_at++; // 10
    if (jd >= toJulian(1972, 7, 1, 0, 0, 0)) delta_at++; // 11
    if (jd >= toJulian(1973, 1, 1, 0, 0, 0)) delta_at++; // 12
    if (jd >= toJulian(1974, 1, 1, 0, 0, 0)) delta_at++; // 13
    if (jd >= toJulian(1975, 1, 1, 0, 0, 0)) delta_at++; // 14
    if (jd >= toJulian(1976, 1, 1, 0, 0, 0)) delta_at++; // 15
    if (jd >= toJulian(1977, 1, 1, 0, 0, 0)) delta_at++; // 16
    if (jd >= toJulian(1978, 1, 1, 0, 0, 0)) delta_at++; // 17
    if (jd >= toJulian(1979, 1, 1, 0, 0, 0)) delta_at++; // 18
    if (jd >= toJulian(1980, 1, 1, 0, 0, 0)) delta_at++; // 19
    if (jd >= toJulian(1981, 7, 1, 0, 0, 0)) delta_at++; // 20
    if (jd >= toJulian(1982, 7, 1, 0, 0, 0)) delta_at++; // 21
    if (jd >= toJulian(1983, 7, 1, 0, 0, 0)) delta_at++; // 22
    if (jd >= toJulian(1985, 7, 1, 0, 0, 0)) delta_at++; // 23
    if (jd >= toJulian(1988, 1, 1, 0, 0, 0)) delta_at++; // 24
    if (jd >= toJulian(1990, 1, 1, 0, 0, 0)) delta_at++; // 25
    if (jd >= toJulian(1991, 1, 1, 0, 0, 0)) delta_at++; // 26
    if (jd >= toJulian(1992, 7, 1, 0, 0, 0)) delta_at++; // 27
    if (jd >= toJulian(1993, 7, 1, 0, 0, 0)) delta_at++; // 28
    if (jd >= toJulian(1994, 7, 1, 0, 0, 0)) delta_at++; // 29
    if (jd >= toJulian(1996, 1, 1, 0, 0, 0)) delta_at++; // 30
    if (jd >= toJulian(1997, 7, 1, 0, 0, 0)) delta_at++; // 31
    if (jd >= toJulian(1999, 1, 1, 0, 0, 0)) delta_at++; // 32
    if (jd >= toJulian(2006, 1, 1, 0, 0, 0)) delta_at++; // 33
    if (jd >= toJulian(2009, 1, 1, 0, 0, 0)) delta_at++; // 34
    if (jd >= toJulian(2012, 7, 1, 0, 0, 0)) delta_at++; // 35
    if (jd >= toJulian(2015, 7, 1, 0, 0, 0)) delta_at++; // 36
    if (jd >= toJulian(2017, 1, 1, 0, 0, 0)) delta_at++; // 37

    const double J2000 = toJulian(2000, 1, 1, 12, 0, 0);
    const double m = m0 + m1 * (jd - J2000) * 86400;
    const double e = m + eb * sin(m);

    const double delT = delta_t_a + k * sin(e) + delta_at;
    return delT;
}

// find the difference between universal and ephemeris time 
// (delT = ET - UT)
double 
delT(const double jd)
{
    double delT;
    if (jd < toJulian(1838, 1, 1, 0, 0, 0))
    {
        delT = deltaETpre1838(jd);
    }
    else
    {
        if (jd < toJulian(1972, 1, 1, 0, 0, 0))
        {
            delT = deltaETpre1972(jd);
        }
        else
        {
            delT = deltaETpost1972(jd);
        }
    }

    /*
    int year, month, day, hour, min;
    double sec;
    fromJulian(jd, year, month, day, hour, min, sec);
    double thisYear = year + (month-1)/12.;
    
    printf("%.1f %f %f %f %f\n", thisYear, deltaETpre1838(jd), 
           deltaETpre1972(jd), deltaETpost1972(jd), delT);
*/    
    return delT;
}

void 
rotateX(double &X, double &Y, double &Z, const double theta)
{
    const double st = sin(theta);
    const double ct = cos(theta);
    const double X0 = X;
    const double Y0 = Y;
    const double Z0 = Z;

    X = X0;
    Y = Y0 * ct + Z0 * st;
    Z = Z0 * ct - Y0 * st;
}

void 
rotateZ(double &X, double &Y, double &Z, const double theta)
{
    const double st = sin(theta);
    const double ct = cos(theta);
    const double X0 = X;
    const double Y0 = Y;
    const double Z0 = Z;

    X = X0 * ct + Y0 * st;
    Y = Y0 * ct - X0 * st;
    Z = Z0;
}

/*
  x = 0 passes through 0 and 2
  y = 0 passes through 0 and 1
  
  Given a point (x, y), compute the area weighting of each pixel.

   --- ---
  | 0 | 1 |
   --- ---
  | 2 | 3 |
   --- ---
*/
void
getWeights(const double t, const double u, double weights[4])
{
    // Weights are from Numerical Recipes, 2nd Edition
    //        weight[0] = (1 - t) * u;
    //        weight[2] = (1-t) * (1-u);
    //        weight[3] = t * (1-u);
    weights[1] = t * u;
    weights[0] = u - weights[1];
    weights[2] = 1 - t - u + weights[1];
    weights[3] = t - weights[1];
}

void
calcGreatArc(const double lat1, const double lon1,
             const double lat2, const double lon2,
             double &trueCourse, double &dist)
{
    /*
     * Equations are from http://www.best.com/~williams/avform.html
     * returned trueCourse is relative to latitude north
     */
    const double sin_lat1 = sin(lat1);
    const double cos_lat1 = cos(lat1);
    const double sin_lat2 = sin(lat2);
    const double cos_lat2 = cos(lat2);
    const double dlon = lon1 - lon2;

    // Arc length between points (in radians)
    double arg = sin_lat1 * sin_lat2 + cos_lat1 * cos_lat2 * cos(dlon); 
    if (arg >= 1)
        dist = 0;
    else if (arg <= -1)
        dist = M_PI;
    else
        dist = acos(arg);

    // True course
    trueCourse = fmod(atan2(sin(dlon) * cos_lat2, 
                            cos_lat1 * sin_lat2 
                            - sin_lat1 * cos_lat2 * cos(dlon)), TWO_PI);
}

double
kepler(const double e, double M)
{
    return ellipticAnomaly(e, fmod(M, TWO_PI));
}

//  Precess rectangular coordinates in B1950 frame to J2000 using
//  Standish precession matrix from Lieske (1998)
void
precessB1950J2000(double &X, double &Y, double &Z)
{
    static const double p[3][3] =
        { { 0.9999256791774783, -0.0111815116768724, -0.0048590038154553 },
          { 0.0111815116959975,  0.9999374845751042, -0.0000271625775175 },
          { 0.0048590037714450, -0.0000271704492210,  0.9999881946023742 } };

    double newX = p[0][0] * X + p[0][1] * Y + p[0][2] * Z;
    double newY = p[1][0] * X + p[1][1] * Y + p[1][2] * Z;
    double newZ = p[2][0] * X + p[2][1] * Y + p[2][2] * Z;

    X = newX;
    Y = newY;
    Z = newZ;
}

// Return the shading function.  For Lambertian shading, the input
// value X is the cosine of the sun-surface-observer angle, and the
// return value is just X.  Using the sqrt of X brightens the image a
// bit.
double
photoFunction(const double x)
{
    return(sqrt(x));
}

static bool
convertEncoding(const bool toNative, ICONV_CONST char *inBuf, char *outBuf)
{
    const size_t length = strlen(inBuf);
    if (length >= MAX_LINE_LENGTH) return false;
#ifdef NO_ICONV
    memcpy(outBuf, inBuf, length + 1);
    return true;
#else
#ifdef HAVE_LIBCHARSET
    const char *encoding = locale_charset();
#else
    const char *encoding = nl_langinfo(CODESET);
#endif
    const char *fromCode = toNative ? "UTF-8" : encoding;
    const char *toCode = toNative ? encoding : "UTF-8";
    iconv_t conv = iconv_open(toCode, fromCode);
    if (conv == (iconv_t) -1) return false;

    size_t inputLeft = length;
    size_t outputLeft = MAX_LINE_LENGTH - 1;
    const bool ok = iconv(conv, &inBuf, &inputLeft, &outBuf, &outputLeft) != (size_t) -1
        && inputLeft == 0
        && iconv(conv, NULL, NULL, &outBuf, &outputLeft) != (size_t) -1;
    *outBuf = '\0';
    iconv_close(conv);
    return ok;
#endif
}

void
strftimeUTF8(string &timeString)
{
    if (timeString.empty()) return;
    char utf8[MAX_LINE_LENGTH];
    char format[MAX_LINE_LENGTH];
    char native[MAX_LINE_LENGTH];
    time_t seconds = Options::getInstance()->TVSec();
    const tm *local = localtime(&seconds);

    if (timeString.size() >= sizeof(utf8) || local == NULL)
    {
        timeString.clear();
        return;
    }
    memcpy(utf8, timeString.c_str(), timeString.size() + 1);
    if (!convertEncoding(true, utf8, format)
        || strftime(native, sizeof(native), format, local) == 0
        || !convertEncoding(false, native, utf8))
    {
        timeString.clear();
        return;
    }
    timeString.assign(utf8);
}

char *
checkLocale(const int category, const char *locale)
{
    static bool showWarning = true;
    char *returnVal = setlocale(category, locale);
    if (locale != NULL)
    {
        if (returnVal == NULL)
        {
            ostringstream errMsg;
            errMsg << "setlocale(";
            switch (category)
            {
            case LC_CTYPE:
                errMsg << "LC_CTYPE";
                break;
            case LC_COLLATE:
                errMsg << "LC_COLLATE";
                break;
            case LC_TIME:
                errMsg << "LC_TIME";
                break;
            case LC_NUMERIC:
                errMsg << "LC_NUMERIC";
                break;
            case LC_MONETARY:
                errMsg << "LC_MONETARY";
                break;
            case LC_MESSAGES:
                errMsg << "LC_MESSAGES";
                break;
            case LC_ALL:
                errMsg << "LC_ALL";
                break;
            default:
                errMsg << "UNKNOWN CATEGORY!";
            }
            errMsg << ", ";
            if (strlen(locale) == 0)
            {
                errMsg << "\"\"";
            }
            else
            {
                errMsg << "\"" << locale << "\"";
            }
            errMsg << ") failed! ";

            if (strlen(locale) == 0)
            {
                errMsg << "Check your LANG environment variable "
                       << "(currently ";
                char *lang = getenv("LANG");
                if (lang == NULL)
                {
                    errMsg << "NULL";
                }
                else
                {
                    errMsg << "\"" << lang << "\"";
                }
                errMsg << "). Setting to \"C\".\n";
                
                if (showWarning)
                {
                    xpWarn(errMsg.str(), __FILE__, __LINE__);
                    showWarning = false;
                }
                returnVal = setlocale(category, "C");
            }
            else
            {
                errMsg << "Trying native ...\n";
                xpWarn(errMsg.str(), __FILE__, __LINE__);
                showWarning = true;
                returnVal = checkLocale(category, "");
            }
        }
    }
    return(returnVal);
}
