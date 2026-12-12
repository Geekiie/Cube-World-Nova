"""Check every movie, then publish the self-contained local playlist."""
from movies import Movie, sequence, av, np
from pathlib import Path
import json, argparse, time

def verify(folder,wait):
    entries=[]
    for c in sequence:
        m=Movie(c)
        path=folder/c.file
        until=time.monotonic()+wait
        while not path.exists() and time.monotonic()<until:time.sleep(1)
        with av.open(str(path)) as co:
            s=co.streams.video[0]
            s.thread_count=1
            assert len(co.streams)==1 and s.codec_context.name=='h264',path
            assert (s.width,s.height,s.average_rate,s.frames)==(1280,720,60,m.frames),path
            frames=0
            sample=round((330+m.hits[0]+30)*.06)
            for f in co.decode(s):
                assert f.pts*s.time_base*60==frames and not f.is_corrupt,(path,frames)
                if frames in (0,sample):
                    pixels=f.to_ndarray(format='gray').astype(np.int16)[150:630:3,40:1240:3]
                    if frames==0:ready=pixels
                    else:
                        for view in np.split(abs(pixels-ready),2,axis=1):
                            assert (view>18).sum()>220,(path,sample)
                frames+=1
            assert frames==m.frames,path
        entries.append(dict(id=c.num,number=f'{c.num:03}',group=c.family,kind=c.kind,
                            name=c.name,verb=c.verb,gear=c.gear,file=c.file,seconds=m.total))
        print(c.num,c.name,frames,flush=True)
    template=Path(__file__).with_name('gallery.html').read_text(encoding='utf8')
    index=template.replace('__CATALOG__',json.dumps(entries,ensure_ascii=False).replace('</','<\\/'))
    (folder/'index.html').write_text(index,encoding='utf8')
    print(len(entries),'clips verified,',sum(round(e['seconds']*60) for e in entries),'frames')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('--wait',type=int,default=0,help='maximum seconds to wait for each pending clip')
    args=parser.parse_args()
    verify(args.folder,args.wait)
