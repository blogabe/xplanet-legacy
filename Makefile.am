SUBDIRS = src

man_MANS = xplanet.1

nobase_dist_data_DATA = \
	xplanet/rgb.txt			\
	xplanet/arcs/README		\
	xplanet/arcs/constellations	\
	xplanet/config/README		\
	xplanet/config/default		\
	xplanet/config/earth_markers	\
	xplanet/config/moon_orbit	\
	xplanet/config/overlay_clouds	\
	xplanet/ephemeris/README	\
	xplanet/fonts/README		\
	xplanet/fonts/FreeMonoBold.ttf	\
	xplanet/images/README		\
	xplanet/images/earth.jpg	\
	xplanet/images/hubble.png       \
	xplanet/images/iss.png          \
	xplanet/images/mgs.png		\
	xplanet/images/night.jpg	\
	xplanet/images/odyssey.png	\
	xplanet/images/shuttle.png      \
	xplanet/images/smile.png        \
	xplanet/images/sublunar.png	\
	xplanet/images/subsolar.png	\
	xplanet/images/sun.jpg		\
	xplanet/markers/README		\
	xplanet/markers/brightStars	\
	xplanet/markers/earth		\
	xplanet/markers/mars		\
	xplanet/markers/moon		\
	xplanet/origin/README		\
	xplanet/origin/cassini		\
	xplanet/origin/galileo		\
	xplanet/satellites/README	\
	xplanet/satellites/iss		\
	xplanet/satellites/iss.tle	\
	xplanet/scattering/README	\
	xplanet/scattering/earthRayleigh \
	xplanet/spice/README		\
	xplanet/spice/asteroids		\
	xplanet/spice/asteroids.krn	\
	xplanet/spice/cassini		\
	xplanet/spice/cassini.krn	\
	xplanet/spice/mgs		\
	xplanet/spice/mgs.krn		\
	xplanet/spice/voyager		\
	xplanet/spice/voyager.krn	\
	xplanet/stars/BSC

EXTRA_DIST = xplanet.1 $(sources) tests/README.md tests/tle_catalog.c

# Keep this focused offline test independent of the GUI and image codecs.
check-local:
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' 0; \
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -I"$(srcdir)/src/libsgp4sdp4" \
	  "$(srcdir)/tests/tle_catalog.c" "$(srcdir)"/src/libsgp4sdp4/sgp_*.c \
	  "$(srcdir)/src/libsgp4sdp4/sgp4sdp4.c" -lm -o "$$tmp/tle-catalog"; \
	"$$tmp/tle-catalog"
