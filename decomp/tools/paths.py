"""Where the tools find CARNAGE.EXE: $CARNAGE_EXE, or decomp/CARNAGE.EXE."""
import os
DECOMP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.environ.get('CARNAGE_EXE', os.path.join(DECOMP, 'CARNAGE.EXE'))
