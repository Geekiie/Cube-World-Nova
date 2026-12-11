-- A private two-speaker conversation. The host chooses both actors and accepts
-- one receipt per turn. The local reader observes the native speech widget.
local M={}
local serial=0
function M.offer(p,candidate,now,send)
    local old=p.exchange
    if old and candidate and old.key==candidate.key and old.stage==candidate.stage and
       old.first==candidate.first and old.second==candidate.second then
        if now>=old.resend then old.resend=now+2000;send(old) end
        return
    end
    if old then p.exchange=nil;send(old,true) end
    if not candidate then return end
    serial=serial+1
    candidate.serial,candidate.turn,candidate.since,candidate.resend=serial,1,now,now+2000
    p.exchange=candidate
    send(candidate)
end

function M.receipt(p,key,stage,number,turn,now,eligible,send,finish)
    local q=p.exchange
    if not q or q.serial~=number or q.key~=key or q.stage~=stage or q.turn~=turn then return end
    local r=p.book.records[key]
    if not r or r.stage~=stage or not eligible(q) then M.offer(p,nil,now,send);return end
    -- Alpha reveals one character every 40 ms. The complete line is then held.
    if now-q.since < #q.lines[turn]*40+750 then return end
    if turn==1 then
        q.turn,q.since,q.resend=2,now,now+2000
        send(q)
    else
        p.exchange=nil;send(q,true);finish(r)
    end
end

function M.receive(state,q,cancel)
    local prev=state.exchange
    if q.serial<(state.lastExchange or 0) then return end
    if cancel then
        if prev and prev.serial<=q.serial then state.exchange=nil end
        state.lastExchange=math.max(state.lastExchange or 0,q.serial)
        return
    end
    if q.serial==(state.lastExchange or 0) and (not prev or prev.turn>=q.turn) then return end
    state.lastExchange,state.exchange=q.serial,q
end

function M.draw(n,e,state,stories,ack)
    local q=state.exchange
    local old=state.readingLine
    -- The old bubble can be dismissed only if it still contains our words.
    if old and (old~=q or state.open) then
        n.listen_line(e.game,old.first,old.second,old.turn,old.text,true)
        state.readingLine=nil
    end
    if not q or state.open then return end
    local r=state.book.records[q.key]
    local step=r and stories[r.k].steps[r.stage]
    if not step or r.stage~=q.stage or step.verb~="listen" then return end
    q.text=step.lines[q.turn]
    if not q.text then return end
    if not q.heard then
        state.readingLine=q
        q.heard=n.listen_line(e.game,q.first,q.second,q.turn,q.text,false)==2
    end
    if q.heard and (not q.sent or state.clock-q.sent>=1000) then
        q.sent=state.clock
        ack(q)
    end
end
return M
