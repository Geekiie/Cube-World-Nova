"""Encode silent 720p60 MP4s. Existing clips are skipped unless explicitly selected."""
from movies import Movie, Studio, av, sequence
from pathlib import Path
import time, numpy as np, argparse

def encode(stage,c,folder):
    dest=folder/c.file
    tmp=folder/f'.{c.num}.partial'
    stage.prepare(c)
    movie=Movie(c)
    with av.open(str(tmp),'w',format='mp4',options={'movflags':'+faststart'}) as co:
        st=co.add_stream('h264_nvenc',rate=60)
        ctx=st.codec_context
        ctx.width,ctx.height=1280,720
        ctx.pix_fmt='yuv420p'
        ctx.options={'preset':'p3','rc':'constqp','qp':'15','bf':'0'}
        for i in range(movie.frames):
            buf=movie.frame(stage,i)
            frame=av.VideoFrame.from_ndarray(np.frombuffer(buf,np.uint8).reshape(720,1280,4),format='rgba')
            frame.pts=i
            for packet in st.encode(frame):co.mux(packet)
        for packet in st.encode():co.mux(packet)
    with av.open(str(tmp)) as co:
        assert co.streams.video[0].frames==movie.frames
    tmp.replace(dest)
    return movie.frames

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('ids',type=int,nargs='*')
    args=parser.parse_args()
    args.folder.mkdir(exist_ok=True)
    stage=Studio()
    for c in sequence:
        if (c.num not in args.ids if args.ids else (args.folder/c.file).exists()):continue
        t=time.time()
        count=encode(stage,c,args.folder)
        print(c.num,c.name,count,round(count/(time.time()-t),1),'fps',flush=True)
