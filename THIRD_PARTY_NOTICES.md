# Third-party notices

This policy covers only rights controlled by ryudegel. Original terms
continue to govern external materials, including items in test evidence.
OMG specifications and vendor documentation remain subject to their own
terms. References and interoperability tests grant no vendor SDK rights.

Fast DDS, Fast CDR, Cyclone DDS, OpenDDS and other independently obtained
test dependencies retain their upstream licenses. Check the exact versions
and include applicable upstream notices before shipping dependencies.

## XTypes

- UMAA 6.0 EXP archive, its contents and associated terms are excluded.
  Keep tests/umaa/fixtures/6.0-exp/LICENSE with the data for each recipient.
  The SDK does not include this fixture.
- Current XTypes XML builds use the internal C++ reader. Earlier builds used libxml2. See https://gitlab.gnome.org/GNOME/libxml2/-/blob/master/Copyright
  and retain the license of the actual version if bundled.
- The CDR Core is a separate SMART DDS component. Check the pinned
  revision and its applicable permissions when building from source.

## Earlier XTypes grants

Earlier copies provided under MIT retain their MIT permissions. The text
below records those grants only. It does not license new work under MIT.

MIT License

Copyright (c) 2026 ryudegel

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
