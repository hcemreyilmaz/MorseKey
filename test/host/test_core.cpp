// Host-side tests for the hardware-independent core. Run: tools/run_host_tests.sh
#include <stdio.h>
#include <string.h>

#include <set>
#include <string>

#include "decoder.h"
#include "kbd_layout.h"
#include "keyer.h"
#include "morse_table.h"
#include "player.h"

using namespace mk;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    if (cond) {                                                        \
      g_pass++;                                                        \
    } else {                                                           \
      g_fail++;                                                        \
      printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);           \
    }                                                                  \
  } while (0)
#define CHECK_STR(got, want)                                                \
  do {                                                                      \
    std::string g_ = (got), w_ = (want);                                    \
    if (g_ == w_) {                                                         \
      g_pass++;                                                             \
    } else {                                                                \
      g_fail++;                                                             \
      printf("FAIL %s:%d\n   got : [%s]\n   want: [%s]\n", __FILE__, __LINE__, \
             g_.c_str(), w_.c_str());                                       \
    }                                                                       \
  } while (0)

// ---------------------------------------------------------------- helpers ----
struct Sink {
  std::string text;
};
static void sinkEmit(uint32_t cp, void* ctx) {
  Sink* s = (Sink*)ctx;
  if (cp == CP_BACKSPACE) {
    if (!s->text.empty()) s->text.pop_back();
    return;
  }
  if (cp == CP_ENTER) {
    s->text += '\n';
    return;
  }
  if (cp == CP_UNKNOWN) {
    s->text += '#';
    return;
  }
  char b[8];
  utf8Encode(cp, b);
  s->text += b;
}

// Plays `text` with the Player and decodes the resulting key line.
static std::string playAndDecode(const char* text, int wpm, bool adaptive,
                                 const MorseTable& table, uint16_t farn = 100) {
  Player pl;
  pl.configure((uint8_t)wpm, farn, &table);
  Decoder dec;
  Sink sink;
  dec.setEmit(sinkEmit, &sink);
  dec.setTable(&table);
  dec.setFixedUnit(adaptive ? 0 : (uint16_t)(1200 / wpm));
  dec.setWordGapUnits(5.0f);

  uint32_t t = 1000;
  if (!pl.start(text, t)) return "<not started>";
  bool prev = false;
  for (int i = 0; i < 600000 && (pl.busy() || i < 10); i++, t++) {
    pl.tick(t);
    if (pl.keyDown() != prev) {
      prev = pl.keyDown();
      dec.onKey(prev, t);
    }
    dec.poll(t);
  }
  for (int i = 0; i < 2000; i++, t++) dec.poll(t);
  // The decoder (correctly) ends the last word with a space after the silence.
  std::string out = sink.text;
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out;
}

// Simulates a paddle script: a list of (start_ms, end_ms) for each paddle.
struct Span {
  uint32_t a, b;
};
static std::string keyerPattern(KeyMode mode, int wpm, std::vector<Span> dit,
                                std::vector<Span> dah, uint32_t endMs,
                                std::string* marks = nullptr) {
  Keyer k;
  k.configure((uint8_t)wpm, mode, false);
  auto held = [](const std::vector<Span>& v, uint32_t t) {
    for (auto& s : v)
      if (t >= s.a && t < s.b) return true;
    return false;
  };
  std::string pat;
  bool prev = false;
  uint32_t downAt = 0;
  uint32_t unit = 1200 / wpm;
  for (uint32_t t = 0; t < endMs; t++) {
    k.tick(t, held(dit, t), held(dah, t));
    if (k.keyDown() && !prev) downAt = t;
    if (!k.keyDown() && prev) {
      uint32_t d = t - downAt;
      pat += (d >= 2 * unit) ? '-' : '.';
      if (marks) *marks += std::to_string(d) + " ";
    }
    prev = k.keyDown();
  }
  return pat;
}

// ------------------------------------------------------------------ tests ----
static void testTable() {
  MorseTable t;
  CHECK(t.decode(".-") == 'A');
  CHECK(t.decode("--..") == 'Z');
  CHECK(t.decode("-----") == '0');
  CHECK(t.decode(".-.-.-") == '.');
  CHECK(t.decode("..--..") == '?');
  CHECK(t.decode("-...-") == '=');
  CHECK(t.decode(".-.-.") == '+');
  CHECK(t.decode(".-.-") == CP_ENTER);
  CHECK(t.decode("........") == CP_BACKSPACE);
  CHECK(t.decode("-.-..") == CP_UNKNOWN);  // Turkish off
  t.setTurkish(true);
  CHECK(t.decode("-.-..") == CP_C_CEDILLA);
  CHECK(t.decode("--.-.") == CP_G_BREVE);
  CHECK(t.decode("---.") == CP_O_UMLAUT);
  CHECK(t.decode("..--") == CP_U_UMLAUT);
  CHECK(t.decode(".--..") == CP_S_CEDILLA);
  // Editing codes
  CHECK(!t.setTrCode(TR_S, ".-"));        // collides with A
  CHECK(!t.setTrCode(TR_S, "-.-.."));     // collides with Ç
  CHECK(!t.setTrCode(TR_S, ".-x"));       // malformed
  CHECK(t.setTrCode(TR_S, "----"));
  CHECK(t.decode("----") == CP_S_CEDILLA);
  CHECK(t.decode(".--..") == CP_UNKNOWN);
  CHECK(t.setTrCode(TR_I, ".-..-"));
  CHECK(t.decode(".-..-") == CP_I_DOT);
  // Encoding
  CHECK_STR(t.encode('a'), ".-");
  CHECK_STR(t.encode(0x00E7), "-.-..");  // ç
  CHECK_STR(t.encode(CP_S_CEDILLA), "----");
  CHECK(t.encode('#') == nullptr);
  t.setTurkish(false);
  CHECK_STR(t.encode(0x00E7), "-.-.");  // transliterated to C
  CHECK_STR(t.encode(0x0131), "..");    // dotless i -> I
  CHECK_STR(t.encode(CP_I_DOT), "..");
  // Prosigns
  CHECK_STR(MorseTable::prosign("ar", 2), ".-.-.");
  CHECK_STR(MorseTable::prosign("SOS", 3), "...---...");
  CHECK(MorseTable::prosign("XX", 2) == nullptr);
  // UTF-8
  const char* s = "aÇş";
  CHECK(utf8Next(s) == 'a');
  CHECK(utf8Next(s) == 0xC7);
  CHECK(utf8Next(s) == 0x15F);
  CHECK(utf8Next(s) == 0);
  // Case folding
  CHECK(MorseTable::upper(0x00E7) == CP_C_CEDILLA);
  CHECK(MorseTable::lower(CP_I_DOT) == 'i');
  CHECK(MorseTable::lower('I') == 'i');
}

static void testKeyerStraight() {
  Keyer k;
  k.configure(20, KeyMode::Straight, false);
  k.tick(0, false, false);
  CHECK(!k.keyDown());
  k.tick(1, true, false);
  CHECK(k.keyDown());
  k.tick(2, false, true);
  CHECK(k.keyDown());
  k.tick(3, false, false);
  CHECK(!k.keyDown());
}

static void testKeyerIambic() {
  // 20 WPM -> dit = 60 ms, dah = 180 ms.
  // Single dit paddle held: repeating dits.
  // dits start at 10, 130, 250, 370 (the paddle is released at 400)
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {{10, 400}}, {}, 800), "....");
  // Single dah paddle held ~600 ms: 180 on + 60 off = 240 per dah -> 3 dahs.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {}, {{10, 600}}, 1200), "---");
  // Squeeze for 250 ms from the start: iambic alternates dit/dah starting with
  // dit (simultaneous press): . - . ... mode B adds one more after release.
  {
    std::string b = keyerPattern(KeyMode::IambicB, 20, {{10, 250}}, {{10, 250}}, 1500);
    // element ends: dit 10-70, gap to 130, dah 130-310, gap -> 370.
    // At release (250) we are inside the dah; mode B then sends one more dit.
    CHECK_STR(b, ".-.");
    std::string a = keyerPattern(KeyMode::IambicA, 20, {{10, 250}}, {{10, 250}}, 1500);
    CHECK_STR(a, ".-");  // mode A: no extra element after release
  }
  // Mode B: squeeze released during the FIRST element: still sends the opposite.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {{10, 40}}, {{10, 40}}, 1500), ".-");
  // Mode A: same squeeze released early -> only the first element.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 20, {{10, 40}}, {{10, 40}}, 1500), ".");
  // Letter C (-.-.) with iambic: squeeze starting on dah needs dah first.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {{40, 400}}, {{10, 400}}, 2000), "-.-.");
  // Tap of the opposite paddle during an element is remembered (mode B).
  // dit held, dah tapped during the first dit: dit, remembered dah, dit.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {{10, 400}}, {{20, 30}}, 1500), ".-.");
  // Mode A paddle memory: dah held, dit tapped briefly during the first dah.
  // dah 10-190, gap, remembered dit 250-310, gap, then dahs while dah is held.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 20, {{40, 60}}, {{10, 1000}}, 1500), "-.---");
  // Same tap in mode B behaves the same way.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 20, {{40, 60}}, {{10, 1000}}, 1500), "-.---");
  // Mode A: tap of the opposite paddle without a squeeze is remembered too.
  // dah 10-100 only, dit tapped 120-140 while the dah is still being sent.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 20, {{120, 140}}, {{10, 100}}, 1500), "-.");
  // Mode A: letter N - dah pressed, dit tapped, then both released before the
  // dah ends. The tap was a new press, so the dit is still sent.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 20, {{40, 60}}, {{10, 100}}, 1500), "-.");
  // Mode A: dit held from the previous dit into the next dah and released
  // there (letter Q) adds no extra dit. 23 WPM: unit 52.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 23, {{300, 530}}, {{0, 600}}, 1500), "--.-");
  // Mode A: a dit held through the end of a dit and released in the gap is
  // not a new press, so no extra dit.
  CHECK_STR(keyerPattern(KeyMode::IambicA, 20, {{10, 100}}, {}, 800), ".");
  // Element timing is exact.
  std::string marks;
  keyerPattern(KeyMode::IambicB, 20, {{10, 260}}, {}, 800, &marks);
  CHECK_STR(marks, "60 60 60 ");
  // WPM change.
  CHECK_STR(keyerPattern(KeyMode::IambicB, 10, {{10, 500}}, {}, 1500), "...");
  // Swap paddles.
  Keyer k;
  k.configure(20, KeyMode::IambicB, true);
  k.tick(0, false, true);  // physical dah pressed -> acts as dit
  k.tick(1, false, true);
  CHECK(k.keyDown());
}

static void testDebounce() {
  Debounce d(5);
  CHECK(!d.update(false, 100));
  CHECK(d.update(true, 101));    // accepted immediately
  CHECK(d.update(false, 102));   // bounce ignored (locked)
  CHECK(d.update(true, 103));
  CHECK(d.update(false, 104));   // still locked
  CHECK(!d.update(false, 107));  // lock over, real release accepted
}

static void testRoundTrip() {
  MorseTable t;
  CHECK_STR(playAndDecode("PARIS", 20, false, t), "PARIS");
  CHECK_STR(playAndDecode("CQ CQ DE TA1TCY K", 20, false, t), "CQ CQ DE TA1TCY K");
  CHECK_STR(playAndDecode("cq de ta1tcy", 25, false, t), "CQ DE TA1TCY");
  CHECK_STR(playAndDecode("RST 599 TU 73 SK", 18, false, t), "RST 599 TU 73 SK");
  CHECK_STR(playAndDecode("A.B,C?D/E=F+G-H", 20, false, t), "A.B,C?D/E=F+G-H");
  CHECK_STR(playAndDecode("QRL?  QRZ?", 30, false, t), "QRL? QRZ?");  // multiple spaces
  CHECK_STR(playAndDecode("TEST <AR> <SK>", 20, false, t), "TEST + #");  // SK has no glyph
  // Adaptive (straight key) decoding after the unit estimate settles.
  CHECK_STR(playAndDecode("PARIS PARIS PARIS", 20, true, t), "PARIS PARIS PARIS");
  CHECK_STR(playAndDecode("PARIS PARIS PARIS", 12, true, t), "PARIS PARIS PARIS");
  // Farnsworth spacing still decodes (fixed unit).
  CHECK_STR(playAndDecode("DE TA1TCY", 20, false, t, 150), "DE TA1TCY");
  // Turkish letters.
  MorseTable tr;
  tr.setTurkish(true);
  CHECK_STR(playAndDecode("ÇAĞRI ÖĞÜŞ", 20, false, tr), "ÇAĞRI ÖĞÜŞ");
  // Turkish off: transliterated on send, plain on decode.
  CHECK_STR(playAndDecode("ÇAĞRI ÖĞÜŞ", 20, false, t), "CAGRI OGUS");
  // Error prosign erases the previous letter.
  CHECK_STR(playAndDecode("ABX<HH>C D", 20, false, t), "ABC D");
  // Nothing sendable.
  Player p;
  p.configure(20, 100, &t);
  CHECK(!p.start("###", 0));
  CHECK(!p.start("", 0));
}

static void testPlayerBasics() {
  MorseTable t;
  Player p;
  p.configure(20, 100, &t);
  CHECK(p.start("E", 0));  // single dit: 60 on, then 180 gap
  CHECK(p.busy());
  CHECK(p.keyDown());
  p.tick(59);
  CHECK(p.keyDown());
  p.tick(60);
  CHECK(!p.keyDown());
  p.tick(239);
  CHECK(p.busy());
  p.tick(240);
  CHECK(!p.busy());
  // stop()
  CHECK(p.start("PARIS", 0));
  p.stop();
  CHECK(!p.busy() && !p.keyDown());
  // PARIS at 20 WPM must take 50 units = 3000 ms (plus the final 3-unit gap).
  CHECK(p.start("PARIS ", 0));
  CHECK(p.durationMs() >= 3000 && p.durationMs() <= 3000 + 7 * 60);
}

static void testLayouts() {
  auto K = [](Layout l, uint32_t cp, bool caps = false) { return mapChar(l, cp, caps); };

  // US
  CHECK(K(Layout::US, 'a').usage == 0x04 && K(Layout::US, 'a').mods == 0);
  CHECK(K(Layout::US, 'A').usage == 0x04 && K(Layout::US, 'A').mods == MOD_SHIFT);
  CHECK(K(Layout::US, 'z').usage == 0x1D);
  CHECK(K(Layout::US, '1').usage == 0x1E && K(Layout::US, '0').usage == 0x27);
  CHECK(K(Layout::US, '?').usage == 0x38 && K(Layout::US, '?').mods == MOD_SHIFT);
  CHECK(K(Layout::US, '@').usage == 0x1F && K(Layout::US, '@').mods == MOD_SHIFT);
  CHECK(K(Layout::US, 0x00E7).usage == 0x06);  // ç falls back to c
  CHECK(K(Layout::US, ' ').usage == HID_SPACE);
  CHECK(K(Layout::US, CP_ENTER).usage == HID_ENTER);
  CHECK(K(Layout::US, CP_BACKSPACE).usage == HID_BACKSPACE);

  // Caps Lock cancels out
  CHECK(K(Layout::US, 'A', true).mods == 0);
  CHECK(K(Layout::US, 'a', true).mods == MOD_SHIFT);
  CHECK(K(Layout::US, '1', true).mods == 0);  // digits unaffected

  // Turkish Q: dotted i lives on the US apostrophe key, dotless on US 'i'.
  CHECK(K(Layout::TR_Q, 'i').usage == 0x34 && K(Layout::TR_Q, 'i').mods == 0);
  CHECK(K(Layout::TR_Q, 'I').usage == 0x0C && K(Layout::TR_Q, 'I').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, CP_I_DOT).usage == 0x34 && K(Layout::TR_Q, CP_I_DOT).mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, 0x0131).usage == 0x0C && K(Layout::TR_Q, 0x0131).mods == 0);
  CHECK(K(Layout::TR_Q, 'a').usage == 0x04);
  CHECK(K(Layout::TR_Q, 'q').usage == 0x14 && K(Layout::TR_Q, 'w').usage == 0x1A);
  CHECK(K(Layout::TR_Q, 0x00E7).usage == 0x37);  // ç  (US '.')
  CHECK(K(Layout::TR_Q, 0x00F6).usage == 0x36);  // ö  (US ',')
  CHECK(K(Layout::TR_Q, 0x015F).usage == 0x33);  // ş  (US ';')
  CHECK(K(Layout::TR_Q, 0x011F).usage == 0x2F);  // ğ  (US '[')
  CHECK(K(Layout::TR_Q, 0x00FC).usage == 0x30);  // ü  (US ']')
  CHECK(K(Layout::TR_Q, CP_C_CEDILLA).mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, '.').usage == 0x38 && K(Layout::TR_Q, '.').mods == 0);
  CHECK(K(Layout::TR_Q, ',').usage == 0x31 && K(Layout::TR_Q, ',').mods == 0);
  CHECK(K(Layout::TR_Q, '?').usage == 0x2D && K(Layout::TR_Q, '?').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, '/').usage == 0x24 && K(Layout::TR_Q, '/').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, '=').usage == 0x27 && K(Layout::TR_Q, '=').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, '+').usage == 0x21 && K(Layout::TR_Q, '+').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_Q, '-').usage == 0x2E && K(Layout::TR_Q, '-').mods == 0);
  CHECK(K(Layout::TR_Q, '@').usage == 0x14 && K(Layout::TR_Q, '@').mods == MOD_ALTGR);
  CHECK(K(Layout::TR_Q, '"').usage == 0);  // deliberately unsupported
  // Caps Lock + 'i' on a Turkish layout: still the dotted key, shift flipped.
  CHECK(K(Layout::TR_Q, 'i', true).mods == MOD_SHIFT);

  // Turkish F: all 26 ASCII letters on distinct keys, Turkish letters too.
  std::set<int> used;
  for (char c = 'a'; c <= 'z'; c++) {
    KeyStroke ks = K(Layout::TR_F, (uint32_t)c);
    CHECK(ks.usage != 0 && ks.mods == 0);
    if (c != 'i') used.insert(ks.usage);
  }
  used.insert(K(Layout::TR_F, 'i').usage);
  CHECK(used.size() == 26);
  for (uint32_t cp : {0x00E7u, 0x011Fu, 0x0131u, 0x00F6u, 0x015Fu, 0x00FCu}) {
    KeyStroke ks = K(Layout::TR_F, cp);
    CHECK(ks.usage != 0 && ks.mods == 0);
    CHECK(used.insert(ks.usage).second);  // no clash with any other letter key
  }
  CHECK(K(Layout::TR_F, 'f').usage == 0x14);  // F is where US Q is
  CHECK(K(Layout::TR_F, 'a').usage == 0x09);  // A is where US F is
  CHECK(K(Layout::TR_F, 'i').usage == 0x16);  // dotted i on US 's'
  CHECK(K(Layout::TR_F, 'I').usage == 0x15 && K(Layout::TR_F, 'I').mods == MOD_SHIFT);
  CHECK(K(Layout::TR_F, '.').usage == 0x37);
  CHECK(K(Layout::TR_F, '@').mods == MOD_ALTGR && K(Layout::TR_F, '@').usage == 0x14);
  CHECK(K(Layout::TR_F, '5').usage == 0x22);

  // Every char the decoder can produce is typeable on every layout
  // (except the one deliberately skipped quote on Turkish layouts).
  MorseTable t;
  t.setTurkish(true);
  for (Layout l : {Layout::US, Layout::TR_Q, Layout::TR_F}) {
    for (const char* p = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,?'!/()&:;=+-_$@ "; *p; p++) {
      if (l != Layout::US && (*p == '\'' && false)) continue;
      KeyStroke ks = K(l, (uint32_t)*p);
      if (ks.usage == 0) {
        printf("   not typeable on %s: '%c'\n", layoutName(l), *p);
        g_fail++;
      } else {
        g_pass++;
      }
    }
  }
}

int main() {
  testTable();
  testKeyerStraight();
  testKeyerIambic();
  testDebounce();
  testRoundTrip();
  testPlayerBasics();
  testLayouts();
  printf("\n%d checks passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
