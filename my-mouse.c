#include <linux/module.h>
#include <linux/hid.h>
#include <linux/input.h>

#define DRIVER_NAME "G402-driver"
#define MY_MOUSE_VID 0x046d
#define MY_MOUSE_PID 0xc07e

struct my_mouse {
    struct hid_device *hid;    // HID device structure
    struct input_dev *input;   // Input device structure
};


// Add this function to handle raw HID data
static int my_mouse_raw_event(struct hid_device *hdev, struct hid_report *report, u8 *data, int size) {
    printk("Raw event data: %*ph\n", size, data);

    struct my_mouse *mouse = hid_get_drvdata(hdev);

    // Example: Parse relative X and Y movement data
    int dx = (int8_t)data[2];
    int dy = (int8_t)data[4];
    int wheel = (int8_t)data[3];

    input_report_rel(mouse->input, REL_X, dx);
    input_report_rel(mouse->input, REL_Y, dy);
    input_report_rel(mouse->input, REL_WHEEL, wheel);

    // Example: Parse button press data
    int left_btn = data[0] & 0x01; // Assuming bit 0 represents left button
    int right_btn = data[0] & 0x02; // Assuming bit 1 represents right button
    int up_side_btn = data[0] & 0x10;
    int down_side_btn = data[0] & 0x08;

    input_report_key(mouse->input, BTN_LEFT, left_btn);
    input_report_key(mouse->input, BTN_RIGHT, right_btn);

    // macro btn
    if (up_side_btn){ // paste
        printk("up side");
        input_report_key(mouse->input, KEY_LEFTCTRL, 1);
        input_report_key(mouse->input, KEY_V, 1);
        input_sync(mouse->input);

        input_report_key(mouse->input, KEY_V, 0);
        input_report_key(mouse->input, KEY_LEFTCTRL, 0);
        input_sync(mouse->input);
    }

    if (down_side_btn){ // copy
        printk("down side");
        input_report_key(mouse->input, KEY_LEFTCTRL, 1);
        input_report_key(mouse->input, KEY_C, 1);
        input_sync(mouse->input);

        input_report_key(mouse->input, KEY_C, 0);
        input_report_key(mouse->input, KEY_LEFTCTRL, 0);
        input_sync(mouse->input);
    }

    input_sync(mouse->input); // Synchronize the input device
    return 0; // Return 0 to indicate success
}

static int my_mouse_probe(struct hid_device *hdev, const struct hid_device_id *id)
{
    struct my_mouse *mouse;
    int ret;


    // Allocate memory for mouse structure
    mouse = devm_kzalloc(&hdev->dev, sizeof(struct my_mouse), GFP_KERNEL);
    if (!mouse)
        return -ENOMEM; // Return memory allocation error if failed

    mouse->hid = hdev;
    hid_set_drvdata(hdev, mouse); // Store mouse structure in HID device data

    // Parse HID report descriptor
    ret = hid_parse(hdev);
    if (ret)
        return ret; // Return error if parsing fails

    // Allocate input device
    mouse->input = devm_input_allocate_device(&hdev->dev);
    if (!mouse->input) {
        dev_err(&hdev->dev, "Unable to allocate input device\n");
        return -ENOMEM; // Return error if input device allocation fails
    }

    // Set basic information for the input device
    mouse->input->name = DRIVER_NAME;
    mouse->input->id.bustype = BUS_USB;
    mouse->input->id.vendor = MY_MOUSE_VID;
    mouse->input->id.product = MY_MOUSE_PID;
    mouse->input->id.version = 1;

    // Set mouse events
    __set_bit(EV_KEY, mouse->input->evbit);
    __set_bit(EV_REL, mouse->input->evbit);
    __set_bit(BTN_LEFT, mouse->input->keybit);
    __set_bit(BTN_RIGHT, mouse->input->keybit);
    __set_bit(REL_X, mouse->input->relbit);
    __set_bit(REL_Y, mouse->input->relbit);
    __set_bit(REL_WHEEL, mouse->input->relbit);

    __set_bit(EV_REL, mouse->input->evbit);
    __set_bit(REL_X, mouse->input->relbit);
    __set_bit(REL_Y, mouse->input->relbit);

    // Register extra key
    __set_bit(KEY_LEFTCTRL, mouse->input->keybit);
    __set_bit(KEY_V, mouse->input->keybit);
    __set_bit(KEY_C, mouse->input->keybit);

    // Register the input device
    ret = input_register_device(mouse->input);
    if (ret) {
        dev_err(&hdev->dev, "Unable to register input device\n");
        return ret; // Return error if registration fails
    }

    // Start the hardware
    ret = hid_hw_start(hdev, HID_CONNECT_DEFAULT);
    if (ret)
        return ret; // Return error if hardware startup fails

    printk("mouse connected");
    return 0; // Return 0 to indicate successful probe
}

static void my_mouse_remove(struct hid_device *hdev)
{
    struct my_mouse *mouse = hid_get_drvdata(hdev);
    input_unregister_device(mouse->input); // Unregister the input device
    // Stop the HID hardware
    hid_hw_stop(hdev);
    printk("mouse disconnect");
}

static const struct hid_device_id my_mouse_id_table[] = {
    { HID_USB_DEVICE(MY_MOUSE_VID, MY_MOUSE_PID) },
    { }
};

MODULE_DEVICE_TABLE(hid, my_mouse_id_table);

static struct hid_driver my_mouse_driver = {
    .name = "my_mouse_driver",
    .id_table = my_mouse_id_table,
    .probe = my_mouse_probe,
    .remove = my_mouse_remove,
    .raw_event = my_mouse_raw_event, // Added this line to handle raw HID data
};

module_hid_driver(my_mouse_driver);

MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("My Custom Mouse Driver");
MODULE_LICENSE("GPL");
