"""Apply diagnostics to generated copies only."""
from pathlib import Path
for unit in ('movieplayer','movieaudiobuffer','moviereadbuffer'):
    src=Path('src/radcore',unit+'.cpp').read_text()
    def insert(anchor,code,after=False):
        global src
        if src.count(anchor)!=1:
            raise ValueError(anchor)
        src=src.replace(anchor,anchor+'\n'+code if after else code+'\n'+anchor)
    if unit=='movieplayer':
        insert('m_videoFramesLeft = header.num_video_frames;', '''
            port_log("[R7] H4M %ux%u video=%u audio=%u channels=%u Hz=%u max=%u/%u",
                header.video.width,header.video.height,header.num_video_frames,header.num_audio_frames,
                header.audio_channels,header.audio_sample_rate,header.max_video_frame_size,header.max_audio_frame_size);
            if(!header.video.width || !header.video.height ||
               header.video.width>2048 || header.video.height>2048)
                port_fatal("[R7] invalid movie dimensions");''')
        insert('m_recordBuffer = fn_801D1564(m_thisAllocator, size);','if(!m_recordBuffer)port_fatal("[R7] record allocation %u",size);',True)
        insert('memset(m_decoderBuffer,','if(!m_decoderBuffer)port_fatal("[R7] decoder allocation failed");')
        insert('samples = m_seqObj.h_sampling * m_seqObj.v_sampling;', '''
            port_log("[R7] HVQM4 initialized sampling %ux%u",m_seqObj.h_sampling,m_seqObj.v_sampling);
            if(!m_seqObj.h_sampling || !m_seqObj.v_sampling)port_fatal("[R7] invalid sampling");''')
        insert('m_record.m_frame = port_swap32(m_record.m_frame);','''
            static unsigned records;
            if(records++<12)port_log("[R7] record type=%u format=%u size=%u frame=%u",m_record.m_type,m_record.m_format,m_record.m_size,m_record.m_frame);
            if(m_record.m_size<4)port_fatal("[R7] truncated record");''',True)
        for label,call in [('video','DecodeFrame(m_recordBuffer, m_frameBase + m_record.m_frame, m_record.m_format);'),('audio','m_audio->AddRecord(m_recordBuffer, m_record.m_frame, m_record.m_format);')]:
            insert(call,'static unsigned calls; if(calls<6||calls%120==0)port_log("[R8] '+label+' decode begin %u fmt=%u",calls,(unsigned)m_record.m_format);')
            insert(call,'if(calls<6||calls%120==0)port_log("[R8] '+label+' decode returned %u",calls); calls++;',True)
        insert('        if (port_movie_frame(display, m_seqObj.frame_width, m_seqObj.frame_height)) {',
            'static unsigned shown; if(shown++<4)port_log("[R8] display frame=%u %ux%u",frame,m_seqObj.frame_width,m_seqObj.frame_height);')
        insert('            } else if (m_state != radMoviePlayerState_Paused) {\n                m_audio->Resume();',
            '{static unsigned r; if(r++<3)port_log("[R8] movie audio resume state=%d",(int)m_state);}',True)
    elif unit=='movieaudiobuffer':
        insert('void MovieAudioBuffer::ReadAsync(void* buffer, unsigned int size) {','static unsigned reads_; if(reads_++<8)port_log("[R8] audio read size=%u pos=%u filled=%u left=%u",size,m_position,m_filled,m_recordsLeft);',True)
        insert('        m_player->Play(false);','{static unsigned p_; if(p_++<3)port_log("[R8] stream play");}')
        insert('m_decodeSize = maxSamples','if(!channels || channels>2 || !sampleRate || maxSamples>0xffffffffu/(2*channels) || sampleRate>0xffffffffu/(2*channels))port_fatal("[R7] unsupported movie audio");')
        insert('fn_80100E74(m_header.m_id','if(!m_ring || !m_decodeBuffer)port_fatal("[R7] movie audio allocation");\n    port_log("[R7] audio ring=%u decode=%u",m_ringSize,m_decodeSize);')
        insert('unsigned int size = samples','if(!m_channels || samples>m_decodeSize/(2*m_channels))port_fatal("[R7] oversized audio record %u",samples);')
    else:
        insert('m_file->ReadAsync(m_writePos, m_pending);','static unsigned reads; if(reads++<4)port_log("[R7] movie read offset=%u bytes=%u",m_filePos,m_pending);')
    Path('nx/out/local/abi',unit+'.cpp').write_text(src)
