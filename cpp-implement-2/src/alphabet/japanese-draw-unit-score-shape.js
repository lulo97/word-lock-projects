(function () {
  'use strict';
  const CFG = window.appConfig.japaneseDrawUnit;
  const BOX = CFG.box;

  function mask(strokes, width, res) { // alpha channel of the strokes drawn at res x res
    const c = document.createElement('canvas');
    c.width = c.height = res;
    const g = c.getContext('2d', { willReadFrequently: true }), k = res / BOX;
    g.lineCap = g.lineJoin = 'round';
    g.lineWidth = width * k;
    strokes.forEach((s) => {
      g.beginPath();
      s.forEach((p, i) => (i ? g.lineTo(p.x * k, p.y * k) : g.moveTo(p.x * k, p.y * k)));
      g.stroke();
    });
    return g.getImageData(0, 0, res, res).data;
  }

  function overlap(user, ref) {        // thin vs thick masks replace the dilation code
    const R = CFG.maskResolution, rt = mask(ref, CFG.thinWidth, R), ut = mask(user, CFG.thinWidth, R), rk = mask(ref, CFG.thickWidth, R), uk = mask(user, CFG.thickWidth, R);
    let refN = 0, refHit = 0, usrN = 0, usrHit = 0;
    for (let i = 3; i < rt.length; i += 4) {
      if (rt[i]) { refN++;
      if (uk[i]) refHit++;
      }
      if (ut[i]) { usrN++;
      if (rk[i]) usrHit++;
      }
    }
    const cov = refN ? refHit / refN : 0, pre = usrN ? usrHit / usrN : 0;
    return { f1: cov + pre ? 2 * cov * pre / (cov + pre) : 0 };
  }

  window.JapaneseDrawUnitScore.overlap = overlap;
})();
