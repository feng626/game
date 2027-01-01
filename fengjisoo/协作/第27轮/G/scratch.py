from study import *
from verify import *
q=(HERE/'改动.patch').read_text().replace('tie+Y*.009f,v(.486f,.021f','tie+Y*.0025f,v(.486f,.008f').replace('v(x,.022f','v(x,.010f').replace('-Y*.006f','-Y*.0175f').replace('v(.135f,.071f','v(.135f,.049f').replace('v(.144f,.072f','v(.144f,.051f')
patch=q.encode()
check(*parse(probe(patch)))
(HERE/'调整.patch').write_bytes(patch)
