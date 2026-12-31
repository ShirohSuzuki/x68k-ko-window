/* sreport.win - Ko-Window status report
   Clean-room reconstruction in C from disassembly of the original
   sreport.win (3,666 bytes; no source in the Ko-Window source set).
   Original: (c)1994,95 H.Ogasawara(COR.) - 小笠原博之様に感謝します。
   This version is not the original source.

   Original display (2 lines):
     "1234eps/12345K"   eps average / free main memory KB
     "12/31 23:59:59"   date / time
   Options: -x -y position, -f font size, -a attribute,
            -s contrast-dim timeout (seconds x100 in original units)
   Changes from the original:
   - eps field widened to 5 digits and the number formatter's pad
     loop terminates on counter < 0 (the original pad loop ran
     backwards forever on a 5-digit eps, corrupting memory).
   - Option -h1 shows the HIMEM line (3-line window);
     -h0 hides it (2-line window like the original, default).
   - Third line added: HIMEM free/total from the WSRVHI.X loader
     info block (INTVCG $21), or "HIMEM -" when not loaded. */

#include	<stdio.h>
#include	<wlib.h>
#include	<doslib.h>

#define		HINF_MAGIC	0x48494E46UL	/* 'HINF' */
#define		NLINES		3
static int	himem_on = 0;	/* -h0: hide HIMEM line (default), -h1: show */

static char	lines[NLINES][32];
static int	fontsize = 12;	/* original default; user rc uses -f10 */
static int	attr = 9;
static long	dim_timeout = 90000;	/* centiseconds */
static long	next_sample;
static long	dim_deadline;
static int	dimmed;
static int	eps_count;
static int	eps_samples[8];
static int	eps_index;
static long	last_time = -1;
static long	last_date = -1;

/* Number to string, right-aligned in width, space padded.
   buf points just past the field.  Unlike the original, the pad
   loop stops when the counter goes negative, so values wider
   than the field simply overflow to the left of the field start
   within the caller's buffer instead of running away. */
static void
strnum( buf, width, num )
char	*buf;
int	width;
unsigned int	num;
{
	char	*p = buf;
	int	n = width;
	do {
		*--p = num % 10 + '0';
		n--;
		num /= 10;
	} while( num );
	while( n > 0 ){
		*--p = ' ';
		n--;
	}
}

static void
strnum0( buf, width, num )
char	*buf;
int	width;
unsigned int	num;
{
	char	*p = buf;
	int	n = width;
	do {
		*--p = num % 10 + '0';
		n--;
		num /= 10;
	} while( num );
	while( n > 0 ){
		*--p = '0';
		n--;
	}
}

static long
ontime_cs()
{
	struct iocs_time t = _iocs_ontime();
	return t.sec;
}

static int
iocs_call( code, arg )
int	code;
int	arg;
{
	int	ret;
	__asm__ volatile (
		"move.l %2,%%d1\n\t"
		"move.l %1,%%d0\n\t"
		"trap #15\n\t"
		"move.l %%d0,%0"
		: "=r" (ret) : "r" (code), "r" (arg)
		: "d0", "d1", "cc", "memory");
	return ret;
}

static void
update_lines()
{
	int	i, sum;
	long	t, d;
	unsigned long	*p;
	char	*ln;

	/* line 1: eps average (8 samples) / free main memory KB */
	sum = 0;
	for( i = 0 ; i < 8 ; i++ )
		sum += eps_samples[i];
	ln = lines[0];
	strcpy( ln, "     eps/     K" );
	strnum( ln + 5, 5, sum >> 3 );
	{ long mf = (long)_dos_malloc( 0xFFFFFF );
	  /* Original text+0x508: MALLOC(0xFFFFFF); if result >=
	     0x82000000 (completely unavailable) show 0, else mask
	     0xFFFFFF (0x81xxxxxx = tail free bytes) >> 10 = KB.
	     WINHI-launched clients get the same main-RAM tail
	     free from the WSRVHI hook (kobhi8), so this matches
	     sreport.win in both launch modes. */
	  if( mf >= 0x82000000L ) mf = 0;
	  strnum( ln + 14, 5, (unsigned int)((mf & 0xFFFFFF) >> 10) ); }

	/* line 2: date / time */
	t = iocs_call( 0x56, 0 );		/* _TIMEGET */
	d = iocs_call( 0x54, 0 );		/* _DATEGET */
	if( t != last_time || d != last_date ){
		int	tb = iocs_call( 0x57, t );	/* _TIMEBIN */
		int	db = iocs_call( 0x55, d );	/* _DATEBIN */
		last_time = t;
		last_date = d;
		ln = lines[1];
		strcpy( ln, "  /   00:00:00" );
		strnum( ln + 2, 2, (db >> 8) & 0xFF );
		strnum0( ln + 5, 2, db & 0xFF );
		strnum0( ln + 8, 2, (tb >> 16) & 0xFF );
		strnum0( ln + 11, 2, (tb >> 8) & 0xFF );
		strnum0( ln + 14, 2, tb & 0xFF );
	}

	/* line 3: HIMEM free / total (WSRVHI.X info block) */
	ln = lines[2];
	p = (unsigned long *)_dos_intvcg( 0x21 );
	if( (unsigned long)p < 0x1000 || (unsigned long)p >= 0xC00000 ||
	    p[0] != HINF_MAGIC ){
		strcpy( ln, "HIMEM -" );
	} else {
		unsigned long total_kb = p[1] >> 10;
		unsigned long used_kb = (p[2] - 0x10000000UL) >> 10;
		unsigned long free_kb = total_kb - used_kb;
		strcpy( ln, "HIMEM   . /   M" );
		strnum( ln + 8, 3, free_kb / 1024 );
		ln[9] = '0' + (free_kb % 1024) * 10 / 1024;
		strnum( ln + 14, 3, total_kb / 1024 );
	}
}

/* Original text+0x000: root-event handler registered with
   WindowSetRootEvent in EventOpen.  Any mouse switch/move or
   key anywhere on screen undims (contrast -2) and resets the
   dim deadline.  Without this registration the reconstruction
   only undimmed on a click on its own window, so a dimmed
   screen did not restore on ordinary mouse/key activity. */
static
RootEvent( wp, info )
WindowID	wp;
EventInfo	*info;
{
	if( info->option == EventMouseSwitch ||
	    info->option == EventMouseMove ||
	    info->option == EventKey ){
		if( dimmed ){
			_iocs_contrast( -2 );
			dimmed = 0;
		}
		dim_deadline = ontime_cs() + dim_timeout;
	}
	return	FALSE;
}

static
EventExec( wp, info )
WindowID	wp;
EventInfo	*info;
{
	long	now;
	switch( info->option ){
	case EventOpen:
		/* Original eventattr $8407: Open/Redraw/Close/
		   MouseSwitch/Interval only.  EventAttrDefault adds
		   Resize/Iconify/Zoom/Key etc.; with ResizeON the
		   server sends EventResize to the client instead of
		   resizing itself, and the extra events disturb
		   move/redraw handling (残像). */
		WindowSetRootEvent( RootEvent );
		WindowSetEventAttr( wp,
			EventOpenON | EventRedrawON | EventCloseON |
			EventMouseSwitchON | EventIntervalON );
		now = ontime_cs();
		next_sample = now + 100;
		dim_deadline = now + dim_timeout;
		WindowRedraw( wp );
		return	TRUE;
	case EventInterval:
		eps_count++;
		now = ontime_cs();
		if( now >= next_sample ){
			next_sample = now + 100;
			eps_samples[eps_index & 7] = eps_count;
			eps_index++;
			eps_count = 0;
			WindowRedraw( wp );
			if( !dimmed && now > dim_deadline ){
				_iocs_contrast( 0 );
				dimmed = 1;
			}
		}
		return	TRUE;
	case EventMouseSwitch:
		if( dimmed ){
			_iocs_contrast( -2 );
			dimmed = 0;
		}
		dim_deadline = ontime_cs() + dim_timeout;
		/* Original: left click on the window starts a move
		   operation (top area) or resize operation (elsewhere).
		   Without this the click was consumed here and moving
		   the window left a残像 at the old position. */
		if( info->LeftON ){
			if( info->x < fontsize * 7 )
				WindowMoveOperation( wp, info );
			else
				WindowResizeOperation( wp, info );
		}
		return	TRUE;
	case EventRedraw: {
		DrawBuf	dbuf[NLINES+2];
		int	nlines = himem_on ? NLINES : 2;
		int	i;
		update_lines();
		/* Original redraw (text+0x28e): clear, shadow frame
		   line over the whole window, then symbols at
		   (1, 1 + i*fontsize).  Window is 15 half-width
		   chars + 2 wide (original 14 chars + 2; +1 char
		   for the 5-digit eps) and nlines*fontsize + 2
		   high.  Without the shadow line and the +1/+2
		   offsets the window looked larger and bolder. */
		DrawSetClear( dbuf, attr & 8 ? attr & 3 : 1 );
		DrawSetLine( dbuf+1, 0, 0,
			fontsize / 2 * 15 + 1, fontsize * nlines + 1,
			ShadowDown, OptionShadow );
		for( i = 0 ; i < nlines ; i++ )
			DrawSetSymbol( dbuf+i+2, 1, 1 + i * fontsize,
				lines[i],
				i == 1 ? attr ^ 4 : attr, fontsize );
		WindowDraw( wp, dbuf, nlines+2 );
		}
		return	TRUE;
	case EventClose:
		WindowClose( wp );
		WindowConnectionClose();
		return	TRUE;
	}
	return	FALSE;
}

WindowMain( argc, argv )
int	argc;
char	**argv;
{
	int	x = 30, y = 30, i;
	argc = AnalyzeArgs( argc, argv, &x, &y, NULL, NULL );
	for( i = 1 ; i < argc ; i++ ){
		if( argv[i][0] == '-' && argv[i][1] == 'f' )
			fontsize = atoi2( argv[i] + 2 );
		else if( argv[i][0] == '-' && argv[i][1] == 'a' )
			attr = atoi2( argv[i] + 2 );
		else if( argv[i][0] == '-' && argv[i][1] == 'h' )
			himem_on = atoi2( argv[i] + 2 );
		else if( argv[i][0] == '-' && argv[i][1] == 's' )
			dim_timeout = atoi2( argv[i] + 2 ) * 100L;
	}
	/* Original uses WindowSimpleOpen (func 9), not WindowOpen:
	   the server adds frame+shadow (SimpleSet/SimpleRedraw) and
	   offsets mouse coordinates by -1.  Plain WindowOpen has
	   no such handling and moving left a残像. */
	/* Original: width = fontsize/2*14 + 2 (14 chars),
	   height = fontsize*2 + 2.  Here 15 chars for the
	   5-digit eps, height follows the line count. */
	WindowSimpleOpen( x, y, fontsize / 2 * 15 + 2,
			fontsize * (himem_on ? NLINES : 2) + 2,
			NULL, EventExec );
}
