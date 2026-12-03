"""Lists the Vulkan loader's core exports, for the cross build's import library."""
import re
import sys
from pathlib import Path

header, output = Path(sys.argv[1]).read_text(), Path(sys.argv[2])
names, core = [], False
for line in header.splitlines():
    if match := re.match(r'#define (VK_\w+) 1$', line):
        core = match[1].startswith('VK_VERSION_')
    elif core and (match := re.match(r'VKAPI_ATTR .* VKAPI_CALL (vk\w+)\(', line)):
        names.append(match[1])
if 'vkCreateInstance' not in names:
    sys.exit('no core functions found in the Vulkan header')
output.write_text('LIBRARY vulkan-1.dll\nEXPORTS\n' + ''.join(f'    {name}\n' for name in names))
