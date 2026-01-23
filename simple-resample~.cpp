
#include "MaxClass_Base.h"
#include "MaxBuffer.h"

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
        
        CLASS_ATTR_LONG(c, "resize", 0L, SimpleResample, m_resize);
        CLASS_ATTR_STYLE_LABEL(c,"resize", 0L,"onoff","Buffer Resize");
        
        CLASS_ATTR_ATOM_LONG(c, "readchan", 0L, SimpleResample, m_read_chan);
        CLASS_ATTR_FILTER_MIN(c, "readchan", 1);
        CLASS_ATTR_LABEL(c,"readchan", 0L, "Buffer Read Channel");

        CLASS_ATTR_LONG(c, "interp", 0L, SimpleResample, m_interp_type);
        CLASS_ATTR_ENUMINDEX(c, "interp", 0L, "none linear hermite bspline lagrange");
        CLASS_ATTR_LABEL(c, "interp", 0L, "Interpolation Type");
        CLASS_ATTR_FILTER_CLIP(c, "interp", 0, 4);

        class_addmethod(c, (method) &SimpleResample::resample_fixed, "resample", A_SYM, A_SYM, A_FLOAT, 0);
        addMethod<SimpleResample, &SimpleResample::assist>(c, "assist");
    }

    SimpleResample(t_object *x, t_symbol *sym, long ac, t_atom *av)
    {
        m_outlet = outlet_new(x, "bang");
        m_resize = true;
        m_read_chan = 1;
        m_write_chan = 1;
    }
    
    void assist(void *b, long m, long a, char *s)
    {
        if (m == ASSIST_OUTLET)
        {
            sprintf(s,"(bang) Complete" );
        }
        else
        {
            sprintf(s,"(messages) Instructions" );
        }
    }
    
    static void resample_fixed(void *x, t_symbol *s, t_symbol *t, double speed)
    {
        static_cast<SimpleResample *>(x)->resample(s, t, speed);
    }
    
    void resample(t_symbol *s, t_symbol *t, double speed)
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
        
        auto channel_offset = [](t_atom_long c) { return static_cast<t_ptr_uint>(c - 1); };
        
        MaxBufferAccess access_source(*this, s);
        MaxBufferAccess access_target(*this, t);
        
        std::vector<double> input;
        std::vector<double> positions;
        std::vector<double> output;

        uintptr_t input_length = access_source.length();
        
        if (!input_length)
        {
            object_error(*this, "Source buffer has no valid contents");
            return;
        }
        
        if (m_read_chan > access_source.chans())
        {
            object_error(*this, "Source buffer doesn't have enough channels");
            return;
        }
        
        if (m_write_chan > access_target.chans())
        {
            object_error(*this, "Target buffer doesn't have enough channels");
            return;
        }
        
        input.resize(input_length);
        
        uintptr_t length = input_length / speed;
        output.resize(length);
        positions.resize(length);
        
        t_ptr_uint read_chan = channel_offset(m_read_chan);
        t_ptr_uint write_chan = channel_offset(m_write_chan);
        
        access_source.read(input.data(), input_length, 0, read_chan);
        access_source.release();
        
        // Make positions
        
        double pos = 0.0;
        
        for (auto i = 0; i < length; i++, pos += speed)
            positions[i] = pos;
        
        // Resample
        
        fetch fetcher (input.data(), input_length);
        
        table_read_zeropad(fetcher, output.data(), positions.data(), length, 1.0, m_interp_type, true);
        
        if (m_resize)
            access_target.resize(length);
        
        access_target.write(output.data(), length, 0, write_chan, 1.0);
        access_target.setDirty();
        
        outlet_bang(m_outlet);
    }
              
    t_atom_long m_read_chan;
    t_atom_long m_write_chan;
    long m_resize;
    t_outlet *m_outlet;
    htl::interp_type m_interp_type;
    
};

void ext_main(void *r)
{
    SimpleResample::makeClass<SimpleResample>(CLASS_BOX, "simple-resample~");
}
