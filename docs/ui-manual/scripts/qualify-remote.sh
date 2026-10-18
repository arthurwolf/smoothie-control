#!/usr/bin/env bash
# Whole-job build/verification only inside the authenticated remote snapshot.
set -euo pipefail
: "${NI_BUILD_REMOTE_JOB:?Use ni-build; never run local compilation.}"
source_root=$PWD
work_root="$(dirname "$source_root")/manual-qualification-work"
mkdir "$work_root"
cp -R "$source_root/." "$work_root/"
cd "$work_root"
export PATH="/home/arthur/.bun/bin:$PATH"
export BUN_INSTALL_CACHE_DIR="$work_root/.bun-cache"
export GEM_HOME="$work_root/.gems"
export GEM_PATH="$GEM_HOME"
export PATH="$GEM_HOME/bin:$PATH"
export MAKEFLAGS=-j4
mkdir "$source_root/manual-output"
# Obtain headers in this job only; never install system packages or change the
# remote Ruby installation. Debian's development package supplies matching 3.3
# headers; the loaded interpreter remains the installed host Ruby.
mkdir ruby-headers
(cd ruby-headers && apt-get download ruby3.3-dev libruby3.3 && for package in ./*.deb; do dpkg-deb --extract "$package" extracted; done) > ruby-headers.log 2>&1
cat > ruby-header-config.rb <<'RUBY'
require 'rbconfig'
base = File.join(__dir__, 'ruby-headers', 'extracted', 'usr', 'include')
header = Dir.glob(File.join(base, '**', 'ruby', 'ruby.h')).find { |path| File.file?(path) }
arch = Dir.glob(File.join(base, '**', 'ruby', 'config.h')).find { |path| File.file?(path) }
library = Dir.glob(File.join(__dir__, 'ruby-headers', 'extracted', 'usr', 'lib', '**', 'libruby-3.3.so')).find { |path| File.file?(path) }
abort 'Private Ruby development headers or link library missing' unless header && arch && library
{'rubyhdrdir' => File.dirname(File.dirname(header)), 'rubyarchhdrdir' => File.dirname(File.dirname(arch)), 'libdir' => File.dirname(library), 'archlibdir' => File.dirname(library)}.each do |key, value|
 RbConfig::CONFIG[key] = value
 RbConfig::MAKEFILE_CONFIG[key] = value
end
RUBY
# Explicitly load the job-local configuration in each extension subprocess.
# This survives distribution-specific RubyGems environment sanitization without
# modifying the installed interpreter, RubyGems sources or host header paths.
cat > install-jekyll.rb <<'RUBY'
require 'rubygems/gem_runner'
require 'rubygems/ext'
require 'rubygems/ext/builder'
header_config = File.join(__dir__, 'ruby-header-config.rb')
extension_command = Module.new do
 define_method(:ruby) { super() + ['-r', header_config] }
end
Gem::Ext::Builder.singleton_class.prepend(extension_command)
Gem::GemRunner.new.run(ARGV)
RUBY
install_status=0
ruby install-jekyll.rb install jekyll --version 3.10.0 --no-document --install-dir "$GEM_HOME" > jekyll-install.log 2>&1 || install_status=$?
if test "$install_status" -eq 0; then
 ruby install-jekyll.rb install kramdown-parser-gfm --version 1.1.0 --no-document --install-dir "$GEM_HOME" >> jekyll-install.log 2>&1 || install_status=$?
fi
jekyll_status=125
if test "$install_status" -eq 0; then
 jekyll_status=0
 (cd docs/ui-manual && jekyll build --trace --destination _site) > jekyll-build.log 2>&1 || jekyll_status=$?
fi
bun install --ignore-scripts --frozen-lockfile > dependencies.log 2>&1
if test "${1:-}" = --infographics-only || test "${1:-}" = --manual-only; then
 # Documentation-only changes do not require rebuilding or qualifying the web
 # runtime. Still decode the manual examples and every hand-written YAML fence.
 example_status=0
 bun docs/ui-manual/scripts/qualify-examples.ts > manual-examples.log 2>&1 || example_status=$?
 browser_status=125
 if test "$jekyll_status" -eq 0 && test "$example_status" -eq 0; then
  browser_status=0
  if test "${1:-}" = --manual-only; then
   MANUAL_ONLY=1 bun docs/ui-manual/scripts/qualify-browser.ts > manual-infographics.log 2>&1 || browser_status=$?
  else
   bun docs/ui-manual/scripts/qualify-infographics.ts > manual-infographics.log 2>&1 || browser_status=$?
  fi
 fi
 for log in ruby-headers.log jekyll-install.log jekyll-build.log dependencies.log manual-examples.log manual-infographics.log; do
  if test -f "$log"; then cp "$log" "$source_root/manual-output/"; fi
 done
 for image in infographic-*.png; do if test -f "$image"; then cp "$image" "$source_root/manual-output/"; fi; done
 for image in manual-*.png; do if test -f "$image"; then cp "$image" "$source_root/manual-output/"; fi; done
 if test -d docs/ui-manual/_site; then cp -R docs/ui-manual/_site "$source_root/manual-output/site"; fi
 printf '{"scope":"infographics","install_exit":%s,"jekyll_exit":%s,"examples_exit":%s,"browser_exit":%s}\n' "$install_status" "$jekyll_status" "$example_status" "$browser_status" > "$source_root/manual-output/result.json"
 exit 0
fi
types_status=0
bun ./node_modules/typescript/bin/tsc --noEmit -p packages/browser-platform/tsconfig.test.json > browser-test-types.log 2>&1 || types_status=$?
manual_types_status=0
bun ./node_modules/typescript/bin/tsc --noEmit -p docs/ui-manual/tsconfig.tools.json > manual-types.log 2>&1 || manual_types_status=$?
example_status=0
bun docs/ui-manual/scripts/qualify-examples.ts > manual-examples.log 2>&1 || example_status=$?
web_status=0
(cd web && bun run build) > manual-web-build.log 2>&1 || web_status=$?
browser_status=125
if test "$jekyll_status" -eq 0 && test "$web_status" -eq 0 && test "$example_status" -eq 0; then
 browser_status=0
 bun docs/ui-manual/scripts/qualify-browser.ts > manual-browser.log 2>&1 || browser_status=$?
fi
for log in ruby-headers.log jekyll-install.log jekyll-build.log dependencies.log manual-examples.log manual-web-build.log manual-browser.log browser-test-types.log manual-types.log; do if test -f "$log"; then cp "$log" "$source_root/manual-output/"; fi; done
for image in manual-*.png example-*.png manual-failure.html; do if test -f "$image"; then cp "$image" "$source_root/manual-output/"; fi; done
if test -d docs/ui-manual/_site; then cp -R docs/ui-manual/_site "$source_root/manual-output/site"; fi
printf '{"install_exit":%s,"jekyll_exit":%s,"examples_exit":%s,"web_exit":%s,"browser_exit":%s,"test_types_exit":%s,"manual_types_exit":%s}\n' "$install_status" "$jekyll_status" "$example_status" "$web_status" "$browser_status" "$types_status" "$manual_types_status" > "$source_root/manual-output/result.json"
