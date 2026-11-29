SUBDIRS = libannotate libdisplay libephemeris libimage libmultiple libplanet libprojection libsgp4sdp4

bin_PROGRAMS = xplanet
EXTRA_DIST = XplanetDesktop.swift

if HAVE_DESKTOP_LAYER
nodist_bin_SCRIPTS = xplanet-desktop
CLEANFILES = xplanet-desktop
clean-local:
	rm -rf .swift-module-cache
xplanet-desktop: $(srcdir)/XplanetDesktop.swift Makefile
	"$(SWIFTC)" -target "$(SWIFT_TARGET)" $(SWIFTFLAGS) -module-cache-path .swift-module-cache -O "$(srcdir)/XplanetDesktop.swift" -o "$@"
endif

EXTRA_xplanet_SOURCES = ParseGeom.c ParseGeom.h

if !HAVE_LIBX11
  parsegeom = ParseGeom.c ParseGeom.h
endif

AM_CPPFLAGS = -DDATADIR=\"$(datadir)@separator@xplanet\" @X_CFLAGS@ @FREETYPE_CFLAGS@ 
AM_LDFLAGS = @xplanet_LDFLAGS@

xplanet_SOURCES = \
	Map.cpp			\
	Map.h			\
	MapReduction.h		\
	OrbitMath.h		\
	Options.cpp		\
	Options.h		\
	Omm.h			\
	Omm.cpp			\
	SceneValidation.h	\
	SceneValidation.cpp	\
	PlanetProperties.h	\
	PlanetProperties.cpp	\
	Ring.cpp		\
	Ring.h			\
	Satellite.h		\
	Satellite.cpp		\
	Separation.h		\
	Separation.cpp		\
	View.cpp		\
	View.h			\
	body.h			\
	buildPlanetMap.h	\
	buildPlanetMap.cpp	\
	createMap.h		\
	createMap.cpp		\
	drawMultipleBodies.cpp	\
	drawProjection.cpp	\
	findBodyXYZ.h		\
	findBodyXYZ.cpp		\
	findFile.h		\
	findFile.cpp		\
	getopt.c		\
	getopt.h		\
	getopt1.c		\
	keywords.h		\
	ParseToken.h		\
	parse.h			\
	parse.cpp  		\
	parseColor.h		\
	parseColor.cpp		\
	printVersion.cpp	\
	readConfig.cpp		\
	readOriginFile.h	\
	readOriginFile.cpp	\
	satrings.h		\
	ssec.cpp		\
	setPositions.h		\
	setPositions.cpp	\
	sphericalToPixel.h	\
	sphericalToPixel.cpp	\
	xpGetopt.h		\
	xpUtil.cpp		\
	xpUtil.h		\
	xplanet.cpp		\
	$(parsegeom)

xplanet_LDADD =	libannotate/libannotate.a		\
		libdisplay/libdisplay.a 		\
		libdisplay/libtimer.a 			\
		libephemeris/libephemeris.a 		\
		libephemeris/libmoons/libmoons.a	\
		libimage/libimage.a 			\
		libmultiple/libmultiple.a		\
		libplanet/libplanet.a 			\
		libprojection/libprojection.a 		\
		libsgp4sdp4/libsgp4sdp4.a		\
		@GRAPHICS_LIBS@ @CSPICE_LIBS@ @X_LIBS@ 	\
		@XSS_LIBS@ @FREETYPE_LIBS@ @AQUA_LIBS@ 	\
		@LIBICONV@ @LIBCHARSET@

if HAVE_AQUA
# Link a test-only renderer; the stub object resolves platform calls before
# libdisplay can pull in its real wallpaper setters.
check-local:
	@set -e; \
	  tmp=$$(mktemp -d "$${TMPDIR:-/tmp}/xplanet-wallpaper-test.XXXXXX"); \
	  trap 'rm -rf -- "$$tmp"' EXIT; \
	  trap 'exit 1' HUP INT TERM; \
	  $(CXXCOMPILE) -c "$(abs_top_srcdir)/tests/wallpaper_stub.cpp" -o "$$tmp/wallpaper-stub.o"; \
	  $(CXXLINK) -o "$$tmp/renderer" $(xplanet_OBJECTS) "$$tmp/wallpaper-stub.o" $(xplanet_LDADD) $(LIBS); \
	  $(SHELL) "$(abs_top_srcdir)/tests/check-wallpaper.sh" "$$tmp/renderer" "$(abs_top_srcdir)/xplanet"
endif
