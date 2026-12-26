
Name: edor
Version: 1.101
Release: 0%{?dist}
License: GPLv3
Summary: Console user interface text editor
Url: https://github.com/colin-i/%{name}
Source0: %{name}-%{version}.tar.gz

BuildArch: x86_64 aarch64

BuildRequires: autoconf automake make bc gcc-c++ ncurses-devel

Requires: ncurses

%description
Console user interface text editor using ncurses.

#-- PREP, BUILD & INSTALL -----------------------------------------------------#
%prep
%autosetup

%build
autoreconf -i
%configure
make

%install
%make_install

#-- FILES ---------------------------------------------------------------------#
%files
%attr(0755, root, root) "%{_bindir}/%{name}"

#-- CHANGELOG -----------------------------------------------------------------#
%changelog
* Sat Dec 26 2026 costin <costin.botescu@gmail.com> 1.101-0
- romanian diacritics (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Mon Nov 23 2026 costin <costin.botescu@gmail.com> 1.100-0
- --save-exit on consoleless (costin.botescu@gmail.com)

* Fri Nov 20 2026 costin <costin.botescu@gmail.com> 1.99-0
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- .oacd always shows splits (costin.botescu@gmail.com)

* Tue Oct 20 2026 costin <costin.botescu@gmail.com> 1.98-0
- save find string, buf save version, full oacf, and fixes (mail@flashixy.com)
- fix position at reload (costin.botescu@gmail.com)
- open .oacf in full (costin.botescu@gmail.com)
- ~/.edorinfo version (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- save find string on exit. remember at start (costin.botescu@gmail.com)

* Fri Sep 18 2026 costin <costin.botescu@gmail.com> 1.96-0
- justify (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- split write back problem fix (costin.botescu@gmail.com)
- sts (costin.botescu@gmail.com)
- oacf at ext verif (costin.botescu@gmail.com)
- oacf content (costin.botescu@gmail.com)
- oacd content (costin.botescu@gmail.com)
- fix at split ext inits. also, integrate there oacd, to do more for that
  (costin.botescu@gmail.com)
- added frameext and dboardext to user settings (costin.botescu@gmail.com)
- oacf oacd Alt+X (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- oac subfiles are now relative to oac (costin.botescu@gmail.com)
- terminal paste burst (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Mon Aug 17 2026 costin <costin.botescu@gmail.com> 1.95-0
- fix redo malloc padding (costin.botescu@gmail.com)
- blank indent guard (costin.botescu@gmail.com)
- indent blank rows fix (costin.botescu@gmail.com)
- save and exit (costin.botescu@gmail.com)
- warning (costin.botescu@gmail.com)

* Fri Jul 17 2026 costin <costin.botescu@gmail.com> 1.94-0
- fix default build (costin.botescu@gmail.com)

* Wed Jul 15 2026 costin <costin.botescu@gmail.com> 1.93-0
- ubsan friendly (costin.botescu@gmail.com)
- asan (costin.botescu@gmail.com)
- another immortal guardian (costin.botescu@gmail.com)
- must also keep the mingw build possible (costin.botescu@gmail.com)
- dirs (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- open file or folder's best file (costin.botescu@gmail.com)
- dirent (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- default inits (costin.botescu@gmail.com)
- get_argfile for folder first file (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- also, reload keys (costin.botescu@gmail.com)
- reload (costin.botescu@gmail.com)

* Thu Jun 11 2026 costin <costin.botescu@gmail.com> 1.92-0
- keep them as the original: short (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- color option (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Sun May 10 2026 costin <costin.botescu@gmail.com> 1.91-0
- annoying extra rows blank behavior keys (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Sun Apr 26 2026 costin <costin.botescu@gmail.com> 1.90-0
- optimizations (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Sun Apr 05 2026 costin <costin.botescu@gmail.com> 1.89-0
- alt ctrl k (costin.botescu@gmail.com)
- when saving mix: remove rule extension, and remove prev extension left of
  format extension (costin.botescu@gmail.com)
- prefs fix (costin.botescu@gmail.com)
- the new preference combo (costin.botescu@gmail.com)
- more plans (costin.botescu@gmail.com)
- one call (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- write_escaped (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- escape plan (costin.botescu@gmail.com)
- split escape plan (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- alt+l info (costin.botescu@gmail.com)
- titles with user option for terminations (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Thu Feb 19 2026 costin <costin.botescu@gmail.com> 1.88-0
- guides (costin.botescu@gmail.com)
- one less comparison at mouse (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- Press instead of Click (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Sun Jan 25 2026 costin <costin.botescu@gmail.com> 1.87-0
- split format with what was left: change,help (costin.botescu@gmail.com)
- write .split file (costin.botescu@gmail.com)
- .split at overall (costin.botescu@gmail.com)
- will make room for a new key that will work with actionswf as3
  (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- and at help (costin.botescu@gmail.com)
- ignore blanks (costin.botescu@gmail.com)
- first part implementation of ctrl alt j (costin.botescu@gmail.com)

* Sat Jan 17 2026 costin <costin.botescu@gmail.com> 1.86-0
- 

* Wed Jan 07 2026 costin <costin.botescu@gmail.com> 1.85-0
- fix a warning (costin.botescu@gmail.com)
- fix for new makepkg (costin.botescu@gmail.com)
- that variable is no longer passed to makepkg (costin.botescu@gmail.com)

* Fri Dec 26 2025 costin <costin.botescu@gmail.com> 1.84-0
- fix com_nr confusion (costin.botescu@gmail.com)

* Mon Nov 03 2025 Costin Botescu <costin.botescu@gmail.com> 1.83-0
- "sync" (costin.b.84@gmail.com)
- display nr of rows. timeout option (costin.b.84@gmail.com)
- not depending on for(;;) (costin.botescu@gmail.com)
- default timeout (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- save timeout option (costin.botescu@gmail.com)
- extra wnoutrefresh. goto fix. (costin.botescu@gmail.com)
- number of rows at start (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Tue Oct 21 2025 Costin Botescu <costin.botescu@gmail.com> 1.81-0
- "sync" (costin.b.84@gmail.com)
- cast (costin.botescu@gmail.com)
- calculate replace number counter (costin.b.84@gmail.com)
- "up" (costin.botescu@gmail.com)
- calculate replace number counter once (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- fix finds counter when replacing a text and the old text is included one or
  multiple times in the new text (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)

* Wed Sep 24 2025 Costin Botescu <costin.botescu@gmail.com> 1.79-0
- indent option to not follow (only positive, negative is not elegant)
  (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- readme (costin.botescu@gmail.com)
- jq name (costin.botescu@gmail.com)

* Fri Jul 11 2025 Costin Botescu <costin.botescu@gmail.com> 1.78-0
- aftercall_aux  tabs at aftercall  and  init_aftercall
  (costin.botescu@gmail.com)
- win auto (costin.botescu@gmail.com)
- appimage (costin.botescu@gmail.com)
- name (costin.botescu@gmail.com)
- escapes (costin.botescu@gmail.com)
- new appimage AppRun (costin.botescu@gmail.com)
- new appimage runtime (costin.botescu@gmail.com)
- test.yml (costin.botescu@gmail.com)

* Thu Jul 03 2025 Costin Botescu <costin.botescu@gmail.com> 1.77-0
- ENTRY_DEBUG not required anymore (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- --file argument (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- some win tests, and since stat, also at arm7 (costin.botescu@gmail.com)
- "up" (costin.botescu@gmail.com)
- same as in configure (costin.botescu@gmail.com)
- "sync" (costin.b.84@gmail.com)

* Sun May 25 2025 Costin Botescu <costin.botescu@gmail.com> 1.76-0
- memmem on older systems (costin.botescu@gmail.com)

* Sun May 25 2025 Costin Botescu <costin.botescu@gmail.com> 1.75-0
- 

* Sun May 25 2025 Costin Botescu <costin.botescu@gmail.com> 1.74-0
- KEY_BACKSPACE (costin.botescu@gmail.com)
- win readme (costin.botescu@gmail.com)
- msys instead of 0 at subrelease (costin.botescu@gmail.com)
- windows msys build (costin.botescu@gmail.com)
- warnings (costin.botescu@gmail.com)
- erroring (costin.botescu@gmail.com)
- memmem (costin.botescu@gmail.com)
- memmem from configure (costin.botescu@gmail.com)
- is_dir  open write  realpath memmem (costin.botescu@gmail.com)
- poll nc_getmouse mkdir(char*) (costin.botescu@gmail.com)
- cross compile considerations (costin.botescu@gmail.com)
- jpg (costin.botescu@gmail.com)
- "sync" (costin.b.84@gmail.com)
- "sync" (costin.b.84@gmail.com)
- "sync" (costin.b.84@gmail.com)
- tumbleweed and leap (costin.botescu@gmail.com)
- "tests" (costin.b.84@gmail.com)
- remote tags (costin.botescu@gmail.com)
- update (costin.botescu@gmail.com)

* Fri May 23 2025 Costin Botescu <costin.botescu@gmail.com> 1.73-0
- alt+q following ctrl+q (costin.botescu@gmail.com)
- suse pub (costin.botescu@gmail.com)
- "sync" (costin.b.84@gmail.com)
- fix pkgarm (costin.botescu@gmail.com)

* Sun May 18 2025 Costin Botescu <costin.b.84@gmail.com> 1.72-0
- alt+q and keys_help (costin.b.84@gmail.com)
- reason at main.sh (costin.botescu@gmail.com)
- Alt+q & keys_help (costin.botescu@gmail.com)
- factory (costin.botescu@gmail.com)
- openSUSE (costin.botescu@gmail.com)
- f1 last row (costin.botescu@gmail.com)
- only ncurses on suse, and test std=c23 (costin.botescu@gmail.com)
- "sync" (costin.b.84@gmail.com)
- "sync" (costin.b.84@gmail.com)
- options (costin.botescu@gmail.com)
- "sync" (costin.b.84@gmail.com)
- "sync" (costin.b.84@gmail.com)
- "sync" (costin.b.84@gmail.com)

* Thu May 08 2025 Costin Botescu <costin.botescu@gmail.com> 1.71-0
- new package built with tito

