
#include <MaxClass_Base.h>
#include <MaxBuffer.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "dependencies/HISSTools_Library/include/table_reader.hpp"


class SimpleResample : public MaxClass_Base
{
public:
    
    static void classInit(t_class *c, t_symbol *nameSpace, const char *classname)
    {
        CLASS_ATTR_ATOM_LONG(c, "writechan", 0L, SimpleResample, m_write_chan);
        CLASS_ATTR_FILTER_MIN(c, "writechan", 1);
        CLASS_ATTR_LABEL(c,"writechan", 0L, "Buffer Write Channel");
        
        CLASS_ATTR_LONG(c, "multichannel", 0L, SimpleResample, m_multichannel);
        CLASS_ATTR_STYLE_LABEL(c,"multichannel", 0L,"onoff","Resample All Channels");
        
        CLASS_ATTR_LONG(c, "resize", 0L, SimpleResample, m_resize);
        CLASS_ATTR_STYLE_LABEL(c,"resize", 0L,"onoff","Buffer Resize");
        
        CLASS_ATTR_ATOM_LONG(c, "readchan", 0L, SimpleResample, m_read_chan);
        CLASS_ATTR_FILTER_MIN(c, "readchan", 1);
        CLASS_ATTR_LABEL(c,"readchan", 0L, "Buffer Read Channel");

        CLASS_ATTR_LONG(c, "interp", 0L, SimpleResample, m_interp_type);
        CLASS_ATTR_ENUMINDEX(c, "interp", 0L, "none linear hermite bspline lagrange");
        CLASS_ATTR_LABEL(c, "interp", 0L, "Interpolation Type");
        CLASS_ATTR_FILTER_CLIP(c, "interp", 0, 4);

        addMethod<SimpleResample, &SimpleResample::resample_fixed>(c, "resample");
        addMethod<SimpleResample, &SimpleResample::assist>(c, "assist");
    }

    SimpleResample(t_object *x, t_symbol *sym, long ac, t_atom *av)
    {
        m_outlet = outlet_new(x, "bang");
        m_resize = true;
        m_multichannel = true;
        m_read_chan = 1;
        m_write_chan = 1;
    }
    
    void assist(void *b, long m, long a, char *s)
    {
        static constexpr int maxAssist = 256;

        if (m == ASSIST_OUTLET)
        {
            snprintf(s, maxAssist, "(bang) Complete" );
        }
        else
        {
            snprintf(s, maxAssist, "(messages) Instructions" );
        }
    }
    
    void resample_fixed(t_symbol *s, long ac, t_atom *av)
    {
        defer(*this, (method) &SimpleResample::resample_internal, s, ac, av);
    }
    
    static void resample_internal(SimpleResample *x, t_symbol *s, long ac, t_atom *av)
    {
        x->resample(s,ac, av);
    }
    
    void resample(t_symbol *ssss, long ac, t_atom *av)
    {
        struct fetch : public htl::table_fetcher<double>
        {
            fetch(double *data, intptr_t size)
            : table_fetcher(size, 1.0), mData(data) {}
            
            t_sample& operator()(intptr_t offset)
            {
                return mData[offset];
            }
            
            double *mData;
        };
        
        if (ac < 3)
        {
            object_error(*this, "not enough arguments to message resample");
            return;
        }
        
        if (atom_gettype(av) != A_SYM || atom_gettype(av + 1) != A_SYM)
        {
            object_error(*this, "incorrect arguments to message resample");
            return;
        }
        
        if (atom_gettype(av + 2) == A_SYM || (atom_getfloat(av + 2) <= 0.0))
        {
            object_error((*this), "invalid speed argument to message resample");
            return;
        }
        
        t_symbol *source = atom_getsym(av);
        t_symbol *target = atom_getsym(av + 1);
        double speed = atom_getfloat(av + 2);
        
        auto channel_offset = [](t_atom_long c) { return static_cast<t_ptr_uint>(c - 1); };
        
        MaxBufferAccess access_source(*this, source);
        MaxBufferAccess access_target(*this, target);
        
        std::vector<std::vector<double>> inputs;
        std::vector<double> positions;
        std::vector<double> output;

        uintptr_t input_length = access_source.length();
        uintptr_t length = input_length / speed;

        if (!input_length)
        {
            object_error(*this, "Source buffer has no valid contents");
            return;
        }
        
        if (!access_source.chans() || (!m_multichannel && (m_read_chan > access_source.chans())))
        {
            object_error(*this, "Source buffer doesn't have enough channels");
            return;
        }
        
        if (!access_target.chans() || (!m_multichannel && (m_write_chan > access_target.chans())))
        {
            object_error(*this, "Target buffer doesn't have enough channels");
            return;
        }
        
        t_ptr_uint read_chan = m_multichannel ? 0 : channel_offset(m_read_chan);
        t_ptr_uint write_chan = m_multichannel ? 0 : channel_offset(m_write_chan);
        t_ptr_uint n_chans = m_multichannel ? access_source.chans() : 1;
        
        inputs.resize(n_chans);
        output.resize(length);
        positions.resize(length);
        
        double sample_rate = access_source.sampleRate();
        
        for (auto it = inputs.begin(); it != inputs.end(); it++)
            it->resize(input_length);

        // Make positions
        
        double pos = 0.0;
        
        for (uintptr_t i = 0; i < length; i++, pos += speed)
            positions[i] = pos;
        
        for (uintptr_t i = 0; i < n_chans; i++)
            access_source.read(inputs[i].data(), input_length, 0, read_chan + i);
        
        access_source.release();
                
        if (m_resize)
        {
            if (access_target.sampleRate() != sample_rate)
                access_target.setSampleRate(sample_rate);
            
            if (m_multichannel)
                access_target.resize(length, n_chans);
            else
                access_target.resize(length);
        }
        
        for (uintptr_t i = 0; i < n_chans; i++)
        {
            if (i >= static_cast<uintptr_t>(access_target.chans()))
                break;
            
            // Resample channel by channel
            
            fetch fetcher (inputs[i].data(), input_length);
            table_read_zeropad(fetcher, output.data(), positions.data(), length, 1.0, m_interp_type, true);
            access_target.write(output.data(), length, 0, write_chan + i, 1.0);
        }
        
        access_target.setDirty();
        
        outlet_bang(m_outlet);
    }
              
    t_atom_long m_read_chan;
    t_atom_long m_write_chan;
    long m_resize;
    long m_multichannel;
    t_outlet *m_outlet;
    htl::interp_type m_interp_type;
};

void ext_main(void *r)
{
    SimpleResample::makeClass<SimpleResample>(CLASS_BOX, "simple-resample~");
}
