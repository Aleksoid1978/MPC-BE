/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef MediaInfo_VvcH
#define MediaInfo_VvcH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Video/File__Nalu.h"
#include <map>
#include <memory>
#include <utility>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Vvc
//***************************************************************************

class File_Vvc : public File__Nalu
{
public :
    //In
    bool   MustParse_VPS_SPS_PPS; //The first block is a VvcDecoderConfigurationRecord

    //Constructor/Destructor
    File_Vvc();
    ~File_Vvc();

private :
    File_Vvc(const File_Vvc &File_Vvc); //No copy
    File_Vvc &operator =(const File_Vvc &); //No copy

    //Structures
    struct profile_tier_level_struct
    {
        int8u   profile_idc{};
        int8u   level_idc{};
        bool    tier_flag{};
        bool    frame_only_constraint_flag{};
        bool    multilayer_enabled_flag{};
    };

    struct hrd_parameters_struct
    {
        struct sched_sel
        {
            int64u  bit_rate_value;
            int64u  cpb_size_value;
            bool    cbr_flag;
        };
        std::vector<sched_sel> NAL; //Of the highest sub-layer
        std::vector<sched_sel> VCL; //Of the highest sub-layer
        int32u  num_units_in_tick{};
        int32u  time_scale{};
        int32u  hrd_cpb_cnt_minus1{};
        int32u  elemental_duration_in_tc_minus1{}; //Of the highest sub-layer, if fixed_pic_rate_within_cvs_flag
        int8u   bit_rate_scale{};
        int8u   cpb_size_scale{};
        bool    general_nal_hrd_params_present_flag{};
        bool    general_vcl_hrd_params_present_flag{};
        bool    general_du_hrd_params_present_flag{};
        bool    fixed_pic_rate_within_cvs_flag{}; //Of the highest sub-layer
    };

    struct vui_parameters_struct
    {
        int32u  chroma_sample_loc_type_frame{(int32u)-1};
        int32u  chroma_sample_loc_type_top_field{(int32u)-1};
        int32u  chroma_sample_loc_type_bottom_field{(int32u)-1};
        int16u  sar_width{};
        int16u  sar_height{};
        int8u   colour_primaries{2};
        int8u   transfer_characteristics{2};
        int8u   matrix_coeffs{2};
        bool    progressive_source_flag{};
        bool    interlaced_source_flag{};
        bool    colour_description_present_flag{};
        bool    full_range_flag{};
    };

    struct video_parameter_set_struct
    {
        std::vector<profile_tier_level_struct> profile_tier_levels; //Per vps_ptl
        std::vector<int8u> layer_ids; //Per layer, vps_layer_id
        std::vector<int8u> layer_ptl_idx; //Per layer, index in profile_tier_levels for the first output layer set which outputs it
        int8u   max_layers_minus1{};
    };

    struct seq_parameter_set_struct
    {
        profile_tier_level_struct   profile_tier_level;
        hrd_parameters_struct       hrd_parameters;
        vui_parameters_struct       vui_parameters;
        int32u  pic_width_max_in_luma_samples{};
        int32u  pic_height_max_in_luma_samples{};
        int32u  conf_win_left_offset{};
        int32u  conf_win_right_offset{};
        int32u  conf_win_top_offset{};
        int32u  conf_win_bottom_offset{};
        int32u  dpb_max_num_reorder_pics{(int32u)-1}; //Of the highest sub-layer, (int32u)-1 if not in the set
        int8u   nuh_layer_id{};
        int8u   video_parameter_set_id{};
        int8u   chroma_format_idc{};
        int8u   bitdepth_minus8{};
        int8u   log2_max_pic_order_cnt_lsb_minus4{};
        int8u   poc_msb_cycle_len{}; //Size of ph_poc_msb_cycle_val, 0 if the picture headers have none
        int8u   NumExtraPhBits{};
        bool    ptl_dpb_hrd_params_present_flag{};
        bool    timing_hrd_params_present_flag{};
        bool    field_seq_flag{};
        bool    vui_parameters_present_flag{};
    };

    struct pic_parameter_set_struct
    {
        int32u  pic_width_in_luma_samples{};
        int32u  pic_height_in_luma_samples{};
        int8u   seq_parameter_set_id{};
    };

    struct picture_header_struct
    {
        int32u  pic_order_cnt_lsb{};
        int32u  poc_msb_cycle_val{};
        int8u   seq_parameter_set_id{};
        bool    non_ref_pic_flag{};
        bool    poc_msb_cycle_present_flag{};
    };

    struct frame_field_info_struct
    {
        int8u   source_scan_type{2};
        bool    field_pic_flag{};
        bool    bottom_field_flag{};
        bool    pairing_indicated_flag{};
        bool    paired_with_next_field_flag{};
        bool    display_fields_from_frame_flag{};
        bool    top_field_first_flag{};
        bool    IsSet{};
    };

    //Streams management
    void Streams_Fill();
    void Streams_Fill(const seq_parameter_set_struct& seq_parameter_set_Item);
    void Streams_Fill_Profile(const profile_tier_level_struct& p);
    void Streams_Finish();

    //Buffer - Synchro
    void Synched_Init();

    //Buffer - Global
    bool NaluFraming_Probe_ConfigurationRecord();
    void Read_Buffer_Unsynched();

    //Buffer - Per element
    void Header_Parse();
    bool Header_Parser_QuickSearch_IsSearched(const int8u* Header);
    void Data_Parse();

    //Elements
    void nal_unit_header(int8u& nal_unit_type);
    void slice_layer();
    void operating_point_information();
    void decoding_capability_information();
    void video_parameter_set();
    void seq_parameter_set();
    void pic_parameter_set();
    void adaptation_parameter_set();
    void picture_header();
    void access_unit_delimiter();
    void end_of_seq();
    void end_of_bitstream();
    void sei();
    void sei_message();
    void sei_message_user_data_registered_itu_t_t35();
    void sei_message_user_data_unregistered(int32u payloadSize);
    void sei_message_frame_field_information();
    void filler_data();

    //Packets - SubElements
    bool picture_header_structure();
    void profile_tier_level(profile_tier_level_struct& p, bool profileTierPresentFlag, int8u MaxNumSubLayersMinus1);
    void general_constraints_info();
    int32u dpb_parameters(int8u MaxSubLayersMinus1, bool subLayerInfoFlag);
    void ref_pic_list_struct(bool long_term_ref_pics_flag, bool inter_layer_prediction_enabled_flag, bool weighted_pred_flag, int8u log2_max_pic_order_cnt_lsb);
    void general_timing_hrd_parameters(hrd_parameters_struct& hrd);
    void ols_timing_hrd_parameters(hrd_parameters_struct& hrd, int8u firstSubLayer, int8u MaxSubLayersVal);
    void sublayer_hrd_parameters(const hrd_parameters_struct& hrd, std::vector<hrd_parameters_struct::sched_sel>& SchedSel);
    void vui_parameters(vui_parameters_struct& vui, int32u payloadSize);

    //Packets - Specific
    void VPS_SPS_PPS();
    void Picture_Begin(bool IsHigherLayer);
    float64 DisplayAspectRatio() const;

    //ITU-T T.35, pictures in display order
    #if defined(MEDIAINFO_T35_YES)
        struct picture_waiting
        {
            int64u  PTS{(int64u)-1};
            std::unique_ptr<File_T35::picture> T35;
        };
        void T35_Parser_Init();
        void T35_Picture_Decoded();
        void T35_Pictures_Output(size_t Waiting_Max);
        void T35_Pictures_Fill();
        std::map<std::pair<int64u, int64s>, picture_waiting> Pictures_Waiting; //Pictures decoded and not output yet, per Pictures_Sequence then per picture order count
        int64u                          Pictures_Sequence{}; //Count of IRAP pictures and of other first pictures
        int64s                          prevPicOrderCntMsb{};
        int32u                          prevPicOrderCntLsb{(int32u)-1}; //(int32u)-1 if the next picture is the first one of a coded video sequence
        int64u                          Pictures_Decoded_PTS{(int64u)-1};
        int64u                          Pictures_Output_Count{}; //(int64u)-1 if not known
        int64u                          Pictures_Output_PTS{(int64u)-1};
        int64u                          Pictures_Duration{(int64u)-1};
    #endif //defined(MEDIAINFO_T35_YES)

    std::vector<stream_payload> Streams;

    //parameter_sets
    std::vector<std::unique_ptr<video_parameter_set_struct> > video_parameter_sets;
    std::vector<std::unique_ptr<seq_parameter_set_struct> >   seq_parameter_sets;
    std::vector<std::unique_ptr<pic_parameter_set_struct> >   pic_parameter_sets;

    //File specific
    size_t                              IFrame_Count{};
    size_t                              Slices_CountInThisFrame{};
    size_t                              MaxSlicesCount{};

    //Temp
    frame_field_info_struct             FrameFieldInfo_Pending; //Of the access unit being parsed
    frame_field_info_struct             FrameFieldInfo_First;
    frame_field_info_struct             FrameFieldInfo_FirstRandomAccess;
    picture_header_struct               PictureHeader; //Of the picture being parsed, if PictureHeader_IsValid
    int8u                               nuh_layer_id{};
    int8u                               nuh_temporal_id_plus1{};
    int8u                               Pictures_LayerId{(int8u)-1}; //Layer of the counted pictures, the highest one met
    bool                                PictureHeader_IsPending{}; //A picture header NAL unit is parsed, its picture begins with the next slice
    bool                                PictureHeader_IsValid{};
    bool                                nuh_reserved_zero_bit{};
};

} //NameSpace

#endif
