.PHONY: test

test:
	PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -p 'test_spotify_m0.py'
	PYTHONDONTWRITEBYTECODE=1 python3 tools/spotify_m0.py --help >/dev/null
