"""Offline smoke test of both print formats. Uses only synthetic values."""
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import subprocess
import shutil

chrome = shutil.which('google-chrome') or shutil.which('chromium')
html = Path('main/index.html').read_text()
with TemporaryDirectory() as work:
    folder = Path(work)
    for count in (1, 4):
        page = folder/'view.html'
        pdf = folder/'card.pdf'
        script = """
        <script>
        window.print=()=>{};
        rcTitle='TEST ONLY';
        rcPins=Array.from({length:100},(_,i)=>String(i).padStart(8,'0')).join('');
        print19(COUNT===4);
        const cells19=[...document.querySelectorAll('#rcSheet .codes span')];
        if(cells19.length===100 && cells19.every((cell,i)=>cell.textContent.endsWith(String(i).padStart(8,'0')))
          && document.querySelectorAll('#rcSheet .slip').length===COUNT
          && rcChecks.length===20 && document.body.classList.contains('rcPrint'))
          document.body.dataset.tested='yes';
        </script>
        """.replace('COUNT',str(count))
        page.write_text(html.replace('</body>',script+'</body>'))
        cmd = [chrome,'--headless','--disable-gpu','--disable-background-networking',
               '--user-data-dir='+str(folder/'profile'), '--no-pdf-header-footer']
        dom = subprocess.check_output(cmd+['--dump-dom',page.as_uri()],timeout=30)
        assert b'data-tested="yes"' in dom
        subprocess.run(cmd+['--print-to-pdf='+str(pdf),page.as_uri()],check=True,timeout=30)
        assert len(re.findall(rb'/Type\s*/Page\b',pdf.read_bytes()))==1
        print('PASS 100 entries on one sheet, slips:',count)
