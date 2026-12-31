export PATH=/root/.devkitsms/bin:$PATH
python3 tools/mkplay.py
rm -rf /tmp/bot; cp -r . /tmp/bot; rm -f /tmp/bot/main.rel /tmp/bot/boss.rel
make -C /tmp/bot EXTRA=-DBOT 2>&1 | grep -iE "error|banks 0"
cp game.noi /tmp/ship.noi; cp /tmp/bot/game.noi game.noi; trap "cp /tmp/ship.noi game.noi" EXIT
smstest /tmp/bot/newt-voltage.sms tests/boot.txt | grep -q "ALL PASSED" || { echo BOOT FAILED; exit 1; }
for t in full pieces; do smstest /tmp/bot/newt-voltage.sms tests/$t.txt > /tmp/$t.log; grep -E "FAIL|STAGE|MINI|bhits|RESULT|spmin" /tmp/$t.log | grep -v "sframe >=" | head -60; grep -c "FAIL.*sframe >=" /tmp/$t.log; done
