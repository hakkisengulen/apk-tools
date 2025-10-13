#!/bin/sh

TESTDIR=$(realpath "${TESTDIR:-"$(dirname "$0")"/..}")
. "$TESTDIR"/testlib.sh

setup_apkroot
APK="$APK --allow-untrusted --no-interactive --force-no-chroot"
if [ -n "$TEST_USERMODE" ]; then
	TEST_USERMODE_WITH_LEADING_SPACE=" $TEST_USERMODE"
else
	TEST_USERMODE_WITH_LEADING_SPACE=$TEST_USERMODE
fi

export TEST_VARIABLE="test"

SCRIPT_HEADER_FILE=script-header
cat <<'EOF' > $SCRIPT_HEADER_FILE
#!/bin/sh
echo args: $@
echo APK_SCRIPT: ${APK_SCRIPT:-unset}
echo APK_PACKAGE: ${APK_PACKAGE:-unset}
echo APK_COMMIT_DESC: ${APK_COMMIT_DESC:-unset}
echo TEST_VARIABLE: ${TEST_VARIABLE:-unset}
EOF

cat $SCRIPT_HEADER_FILE - <<'EOF' > pre.sh
echo Hello from pre.sh
echo Hello to stderr from pre.sh >&2
EOF

cat $SCRIPT_HEADER_FILE - <<'EOF' > post.sh
echo Hello from post.sh
echo Hello to stderr from post.sh >&2
EOF
$APK mkpkg -I name:scripts -I version:1.0 -s pre-install:pre.sh -s post-install:post.sh -o scripts-1.0.apk

COMMIT_HOOK_PATH="$TEST_ROOT"/etc/apk/commit_hooks.d/commit_hook.sh
cat $SCRIPT_HEADER_FILE - <<'EOF' > "$COMMIT_HOOK_PATH"
echo Hello from commit_hook.sh
echo Hello to stderr from commit_hook.sh -- $1 >&2
EOF
chmod +x "$COMMIT_HOOK_PATH"

APK_ADD_INITDB="$APK add --initdb$TEST_USERMODE_WITH_LEADING_SPACE scripts-1.0.apk"
echo "Comparing output for APK_ADD_INITDB"
$APK_ADD_INITDB > apk-stdout.log 2> apk-stderr.log

diff -u - apk-stdout.log <<EOF || assert "wrong scripts result"
commit_hook.sh: args: pre-commit
commit_hook.sh: APK_SCRIPT: pre-commit
commit_hook.sh: APK_PACKAGE: unset
commit_hook.sh: APK_COMMIT_DESC: $APK_ADD_INITDB
commit_hook.sh: TEST_VARIABLE: unset
commit_hook.sh: Hello from commit_hook.sh
(1/1) Installing scripts (1.0)
scripts-1.0.pre-install: Executing script...
scripts-1.0.pre-install: args: 1.0
scripts-1.0.pre-install: APK_SCRIPT: pre-install
scripts-1.0.pre-install: APK_PACKAGE: scripts
scripts-1.0.pre-install: APK_COMMIT_DESC: unset
scripts-1.0.pre-install: TEST_VARIABLE: unset
scripts-1.0.pre-install: Hello from pre.sh
scripts-1.0.post-install: Executing script...
scripts-1.0.post-install: args: 1.0
scripts-1.0.post-install: APK_SCRIPT: post-install
scripts-1.0.post-install: APK_PACKAGE: scripts
scripts-1.0.post-install: APK_COMMIT_DESC: unset
scripts-1.0.post-install: TEST_VARIABLE: unset
scripts-1.0.post-install: Hello from post.sh
commit_hook.sh: args: post-commit
commit_hook.sh: APK_SCRIPT: post-commit
commit_hook.sh: APK_PACKAGE: unset
commit_hook.sh: APK_COMMIT_DESC: $APK_ADD_INITDB
commit_hook.sh: TEST_VARIABLE: unset
commit_hook.sh: Hello from commit_hook.sh
OK: 0 MiB in 1 packages
EOF

diff -u - apk-stderr.log <<EOF || assert "wrong scripts result"
commit_hook.sh: Hello to stderr from commit_hook.sh -- pre-commit
scripts-1.0.pre-install: Hello to stderr from pre.sh
scripts-1.0.post-install: Hello to stderr from post.sh
commit_hook.sh: Hello to stderr from commit_hook.sh -- post-commit
EOF

$APK del scripts
APK_ADD_PRESERVE_ENV="$APK add --preserve-env$TEST_USERMODE_WITH_LEADING_SPACE scripts-1.0.apk"
echo Comparing output for APK_ADD_PRESERVE_ENV

$APK_ADD_PRESERVE_ENV | diff -u /dev/fd/4 4<<EOF - || assert "wrong scripts result"
commit_hook.sh: args: pre-commit
commit_hook.sh: APK_SCRIPT: pre-commit
commit_hook.sh: APK_PACKAGE: unset
commit_hook.sh: APK_COMMIT_DESC: $APK_ADD_PRESERVE_ENV
commit_hook.sh: TEST_VARIABLE: test
commit_hook.sh: Hello from commit_hook.sh
(1/1) Installing scripts (1.0)
scripts-1.0.pre-install: Executing script...
scripts-1.0.pre-install: args: 1.0
scripts-1.0.pre-install: APK_SCRIPT: pre-install
scripts-1.0.pre-install: APK_PACKAGE: scripts
scripts-1.0.pre-install: APK_COMMIT_DESC: unset
scripts-1.0.pre-install: TEST_VARIABLE: test
scripts-1.0.pre-install: Hello from pre.sh
scripts-1.0.post-install: Executing script...
scripts-1.0.post-install: args: 1.0
scripts-1.0.post-install: APK_SCRIPT: post-install
scripts-1.0.post-install: APK_PACKAGE: scripts
scripts-1.0.post-install: APK_COMMIT_DESC: unset
scripts-1.0.post-install: TEST_VARIABLE: test
scripts-1.0.post-install: Hello from post.sh
commit_hook.sh: args: post-commit
commit_hook.sh: APK_SCRIPT: post-commit
commit_hook.sh: APK_PACKAGE: unset
commit_hook.sh: APK_COMMIT_DESC: $APK_ADD_PRESERVE_ENV
commit_hook.sh: TEST_VARIABLE: test
commit_hook.sh: Hello from commit_hook.sh
OK: 0 MiB in 1 packages
EOF
