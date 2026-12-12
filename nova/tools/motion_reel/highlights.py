"""Normal-speed comparison reel of the revised attacks. No intermediary movies."""
from movies import Movie, Studio, av, sequence, np
from pathlib import Path
from copy import copy
import sys

def highlights(dest,great_only=False):
    ids=[2,1] if great_only else [2,1,3005,3007,3010,3018,3038,3040,3046,3051,3202,3224]
    selection=[copy(next(c for c in sequence if c.id==key)) for key in ids]
    studio=Studio()
    i=0
    with av.open(str(dest),'w',format='mp4',options={'movflags':'+faststart'}) as co:
        st=co.add_stream('h264_nvenc',rate=60)
        ctx=st.codec_context
        ctx.width,ctx.height=1280,720
        ctx.pix_fmt='yuv420p'
        ctx.options={'preset':'p3','rc':'constqp','qp':'15','bf':'0'}
        for num,c in enumerate(selection,1):
            c.num=num
            c.series=len(selection)
            m=Movie(c)
            m.replay=False
            m.frames=max(134,round((m.span+875)*.06))
            m.total=m.frames/60
            studio.prepare(c)
            print(num,c.name,round(i/60,2),m.frames,flush=True)
            for j in range(m.frames):
                data=m.frame(studio,j)
                f=av.VideoFrame.from_ndarray(np.frombuffer(data,np.uint8).reshape(720,1280,4),format='rgba')
                f.pts=i
                for packet in st.encode(f):co.mux(packet)
                i+=1
        for packet in st.encode():co.mux(packet)
    with av.open(str(dest)) as co:
        stream=co.streams.video[0]
        stream.codec_context.thread_count=1
        assert stream.frames==i and stream.average_rate==60
        for j,frame in enumerate(co.decode(stream)):
            assert frame.pts*stream.time_base*60==j and not frame.is_corrupt
        assert j+1==i
    print(i,'frames verified')

if __name__=='__main__':highlights(Path(sys.argv[1]),'--greatsword' in sys.argv[2:])
